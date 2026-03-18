#include "json_reader.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

JsonReader::JsonReader(TransportCatalogue& catalogue, map_renderer::MapRenderer& renderer, RequestHandler& handler)
    : catalogue_(catalogue), renderer_(renderer), handler_(handler) {
}

void JsonReader::ProcessInput(const json::Document& doc) {
    const auto& root = doc.GetRoot().AsMap();
    
    if (root.count("base_requests")) {
        ProcessBaseRequests(root.at("base_requests").AsArray());
    }
    
    if (root.count("render_settings")) {
        ProcessRenderSettings(root.at("render_settings").AsMap());
    }
    
    if (root.count("routing_settings")) {
        ProcessRoutingSettings(root.at("routing_settings").AsMap());
    }
    
    if (root.count("stat_requests")) {
        const auto& stat_requests = root.at("stat_requests").AsArray();
        if (stat_requests.size() > 2000) {
            throw runtime_error("Too many stat requests (max 2000)");
        }
        json::Array responses = ProcessStatRequests(stat_requests);
        json::Print(json::Document{json::Node(move(responses))}, cout);
    }
}

void JsonReader::ProcessBaseRequests(const json::Array& requests) {
    size_t stop_count = 0;
    size_t bus_count = 0;
    
    for (const auto& request : requests) {
        const auto& request_map = request.AsMap();
        const string& type = request_map.at("type").AsString();
        
        if (type == "Stop") {
            stop_count++;
            if (stop_count > 100) {
                throw runtime_error("Too many stops (max 100)");
            }
        } else if (type == "Bus") {
            bus_count++;
            if (bus_count > 100) {
                throw runtime_error("Too many buses (max 100)");
            }
        }
    }
    
    for (const auto& request : requests) {
        const auto& request_map = request.AsMap();
        const string& type = request_map.at("type").AsString();
        
        if (type == "Stop") {
            ProcessStopRequest(request_map);
        }
    }
    
    for (const auto& request : requests) {
        const auto& request_map = request.AsMap();
        const string& type = request_map.at("type").AsString();
        
        if (type == "Stop") {
            ProcessStopDistances(request_map);
        }
    }
    
    for (const auto& request : requests) {
        const auto& request_map = request.AsMap();
        const string& type = request_map.at("type").AsString();
        
        if (type == "Bus") {
            ProcessBusRequest(request_map);
        }
    }
}

void JsonReader::ProcessStopRequest(const json::Dict& request) {
    string name = request.at("name").AsString();
    double lat = request.at("latitude").AsDouble();
    double lng = request.at("longitude").AsDouble();
    
    catalogue_.AddStop(move(name), {lat, lng});
}

void JsonReader::ProcessStopDistances(const json::Dict& request) {
    string from_stop = request.at("name").AsString();
    
    if (request.count("road_distances")) {
        const auto& distances_map = request.at("road_distances").AsMap();
        for (const auto& [to_stop, distance_node] : distances_map) {
            int distance = distance_node.AsInt();
            catalogue_.SetDistanceBetweenStops(from_stop, to_stop, distance);
        }
    }
}

void JsonReader::ProcessBusRequest(const json::Dict& request) {
    string name = request.at("name").AsString();
    bool is_roundtrip = request.at("is_roundtrip").AsBool();
    
    vector<string> stops;
    for (const auto& stop_node : request.at("stops").AsArray()) {
        stops.push_back(stop_node.AsString());
    }
    
    if (stops.size() > 100) {
        throw runtime_error("Too many stops in route (max 100)");
    }
    
    catalogue_.AddBusRoute(move(name), stops, is_roundtrip);
}

void JsonReader::ProcessRenderSettings(const json::Dict& settings) {
    map_renderer::RenderSettings render_settings;
    
    if (settings.count("width")) render_settings.width = settings.at("width").AsDouble();
    if (settings.count("height")) render_settings.height = settings.at("height").AsDouble();
    if (settings.count("padding")) render_settings.padding = settings.at("padding").AsDouble();
    if (settings.count("line_width")) render_settings.line_width = settings.at("line_width").AsDouble();
    if (settings.count("stop_radius")) render_settings.stop_radius = settings.at("stop_radius").AsDouble();
    if (settings.count("bus_label_font_size")) render_settings.bus_label_font_size = settings.at("bus_label_font_size").AsInt();
    if (settings.count("stop_label_font_size")) render_settings.stop_label_font_size = settings.at("stop_label_font_size").AsInt();
    if (settings.count("underlayer_width")) render_settings.underlayer_width = settings.at("underlayer_width").AsDouble();
    
    if (settings.count("bus_label_offset")) {
        const auto& offset = settings.at("bus_label_offset").AsArray();
        render_settings.bus_label_offset = svg::Point(offset[0].AsDouble(), offset[1].AsDouble());
    }
    
    if (settings.count("stop_label_offset")) {
        const auto& offset = settings.at("stop_label_offset").AsArray();
        render_settings.stop_label_offset = svg::Point(offset[0].AsDouble(), offset[1].AsDouble());
    }
    
    if (settings.count("underlayer_color")) {
        render_settings.underlayer_color = ParseColor(settings.at("underlayer_color"));
    }
    
    if (settings.count("color_palette")) {
        render_settings.color_palette.clear();
        for (const auto& color_node : settings.at("color_palette").AsArray()) {  
            render_settings.color_palette.push_back(ParseColor(color_node));
        }
    }
}

void JsonReader::ProcessRoutingSettings(const json::Dict& settings) {
    RoutingSettings routing_settings;
    routing_settings.bus_wait_time = settings.at("bus_wait_time").AsInt();
    routing_settings.bus_speed = settings.at("bus_velocity").AsDouble();
    
    handler_.SetRoutingSettings(routing_settings);
}

json::Array JsonReader::ProcessStatRequests(const json::Array& requests) {
    json::Array responses;
    size_t map_count = 0;
    
    for (const auto& request : requests) {
        const auto& request_map = request.AsMap();
        const string& type = request_map.at("type").AsString();
        int id = request_map.at("id").AsInt();
        
        if (type == "Map") {
            map_count++;
            if (map_count > 2) {
                throw runtime_error("Too many map requests (max 2)");
            }
        }
        
        if (type == "Bus") {
            responses.push_back(ProcessBusStatRequest(request_map, id));
        } else if (type == "Stop") {
            responses.push_back(ProcessStopStatRequest(request_map, id));
        } else if (type == "Map") {
            responses.push_back(ProcessMapStatRequest(id));
        } else if (type == "Route") {
            responses.push_back(ProcessRouteStatRequest(request_map, id));
        }
    }
    
    return responses;
}

json::Node JsonReader::ProcessBusStatRequest(const json::Dict& request, int id) {
    json::Dict response;
    response["request_id"] = json::Node(id);
    
    string name = request.at("name").AsString();
    auto bus_info = handler_.GetBusInfo(name);
    
    if (bus_info) {
        response["route_length"] = json::Node(static_cast<int>(bus_info->route_length));
        response["stop_count"] = json::Node(static_cast<int>(bus_info->stops_count));
        response["unique_stop_count"] = json::Node(static_cast<int>(bus_info->unique_stops_count));
        response["curvature"] = json::Node(bus_info->curvature);
    } else {
        response["error_message"] = json::Node(string("not found"));
    }
    
    return json::Node(move(response));
}

json::Node JsonReader::ProcessStopStatRequest(const json::Dict& request, int id) {
    json::Dict response;
    response["request_id"] = json::Node(id);
    
    string name = request.at("name").AsString();
    auto stop_info = handler_.GetStopInfo(name);
    
    if (stop_info) {
        json::Array buses;
        for (string_view bus : *stop_info) {
            buses.push_back(json::Node(string(bus)));
        }
        response["buses"] = json::Node(move(buses));
    } else {
        response["error_message"] = json::Node(string("not found"));
    }
    
    return json::Node(move(response));
}

json::Node JsonReader::ProcessMapStatRequest(int id) {
    json::Dict response;
    response["request_id"] = json::Node(id);
    
    string map_svg = handler_.RenderMap();
    response["map"] = json::Node(move(map_svg));
    
    return json::Node(move(response));
}

json::Node JsonReader::ProcessRouteStatRequest(const json::Dict& request, int id) {
    json::Dict response;
    response["request_id"] = json::Node(id);
    
    string from = request.at("from").AsString();
    string to = request.at("to").AsString();
    
    auto route_info = handler_.GetRouteInfo(from, to);
    
    if (route_info) {
        response["total_time"] = json::Node(route_info->total_time);
        
        json::Array items;
        for (const auto& item : route_info->items) {
            json::Dict item_dict;
            item_dict["type"] = json::Node(item.type);
            item_dict["time"] = json::Node(item.time);
            
            if (item.type == "Wait") {
                item_dict["stop_name"] = json::Node(item.name);
            } else if (item.type == "Bus") {
                item_dict["bus"] = json::Node(item.name);
                item_dict["span_count"] = json::Node(item.peregon_count);
            }
            
            items.push_back(json::Node(move(item_dict)));
        }
        
        response["items"] = json::Node(move(items));
    } else {
        response["error_message"] = json::Node(string("not found"));
    }
    
    return json::Node(move(response));
}

svg::Color JsonReader::ParseColor(const json::Node& color_node) {
    if (color_node.IsString()) {
        return color_node.AsString();
    } else if (color_node.IsArray()) {
        const auto& arr = color_node.AsArray();
        if (arr.size() == 3) {
            return svg::Rgb(
                static_cast<uint8_t>(arr[0].AsInt()),
                static_cast<uint8_t>(arr[1].AsInt()),
                static_cast<uint8_t>(arr[2].AsInt())
            );
        } else if (arr.size() == 4) {
            return svg::Rgba(
                static_cast<uint8_t>(arr[0].AsInt()),
                static_cast<uint8_t>(arr[1].AsInt()),
                static_cast<uint8_t>(arr[2].AsInt()),
                arr[3].AsDouble()
            );
        }
    }
    return svg::Color();
}