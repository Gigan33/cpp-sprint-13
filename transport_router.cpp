#include "transport_router.h"
#include <algorithm>
#include <stdexcept>

TransportRouter::TransportRouter(const TransportCatalogue& catalogue)
    : catalogue_(catalogue) {
}

void TransportRouter::SetRoutingSettings(const RoutingSettings& settings) {
    settings_ = settings;
}

void TransportRouter::BuildGraph() {
    vertex_info_.clear();
    edge_data_.clear();
    stop_to_wait_vertex_.clear();
    stop_to_bus_vertex_.clear();

    const auto& stops = catalogue_.GetAllStops();
    
    if (stops.size() > TransportCatalogue::MAX_STOPS) {
        throw std::runtime_error("Too many stops in graph building");
    }

    size_t vertex_count = stops.size() * 2;
    if (vertex_count > 200) {
        throw std::runtime_error("Vertex count exceeds maximum");
    }
    
    graph_ = std::make_unique<graph::DirectedWeightedGraph<double>>(vertex_count);

    size_t vertex_id = 0;
    for (const auto& stop : stops) {
        vertex_info_[vertex_id] = {stop.name, true};
        stop_to_wait_vertex_[stop.name] = vertex_id;
        vertex_id++;

        vertex_info_[vertex_id] = {stop.name, false};
        stop_to_bus_vertex_[stop.name] = vertex_id;
        vertex_id++;
    }

    for (const auto& stop : stops) {
        size_t wait_vertex = stop_to_wait_vertex_.at(stop.name);
        size_t bus_vertex = stop_to_bus_vertex_.at(stop.name);
        
        AddWaitEdge(wait_vertex, bus_vertex, stop.name);
    }

    for (const auto& stop : stops) {
        size_t bus_vertex = stop_to_bus_vertex_.at(stop.name);
        size_t wait_vertex = stop_to_wait_vertex_.at(stop.name);

        graph::Edge<double> transfer_edge;
        transfer_edge.from = bus_vertex;
        transfer_edge.to = wait_vertex;
        transfer_edge.weight = 0.0;
        
        size_t edge_id = graph_->AddEdge(transfer_edge);
        edge_data_[edge_id] = {"", 0, 0.0, stop.name, stop.name};
    }

    AddBusEdges();

    router_ = std::make_unique<graph::Router<double>>(*graph_);
}

void TransportRouter::AddWaitEdge(size_t wait_vertex, size_t bus_vertex, const std::string& stop_name) {
    graph::Edge<double> wait_edge;
    wait_edge.from = wait_vertex;
    wait_edge.to = bus_vertex;
    wait_edge.weight = static_cast<double>(settings_.bus_wait_time);
    
    size_t edge_id = graph_->AddEdge(wait_edge);
    edge_data_[edge_id] = {"", 0, static_cast<double>(settings_.bus_wait_time), stop_name, stop_name};
}

void TransportRouter::AddBusEdges() {
    const auto& routes = catalogue_.GetAllRoutes();
    
    if (routes.size() > TransportCatalogue::MAX_BUSES) {
        throw std::runtime_error("Too many buses in graph building");
    }
    
    for (const auto& route : routes) {
        AddBusEdgeForRoute(route);
    }
}

void TransportRouter::AddBusEdgeForRoute(const BusRoute& route) {
    const auto& stops = route.stops;
    if (stops.size() < 2) return;
    
    if (stops.size() > TransportCatalogue::MAX_STOPS_IN_ROUTE) {
        throw std::runtime_error("Too many stops in route");
    }
    
    if (route.is_circular) {
        size_t n = stops.size();
        
        for (size_t i = 0; i < n; ++i) {
            size_t max_steps = std::min(n - 1, size_t(50));
            
            for (size_t steps = 1; steps <= max_steps; ++steps) {
                int accumulated_distance = 0;
                bool valid_route = true;

                for (size_t step = 0; step < steps; ++step) {
                    size_t from_idx = (i + step) % n;
                    size_t to_idx = (i + step + 1) % n;
                    
                    int dist = catalogue_.GetDistanceBetweenStops(
                        stops[from_idx]->name, stops[to_idx]->name);
                    
                    if (dist == 0) {
                        valid_route = false;
                        break;
                    }
                    accumulated_distance += dist;
                }
                
                if (valid_route && accumulated_distance > 0) {
                    size_t to_idx = (i + steps) % n;
                    double travel_time = CalculateTravelTime(accumulated_distance);
                    AddBusEdge(stops[i], stops[to_idx], route.bus_number, steps, travel_time);
                }
            }
        }
    } else {
        size_t max_span = std::min(stops.size(), size_t(50));
        
        for (size_t i = 0; i < stops.size(); ++i) {
            int accumulated_distance = 0;
            
            for (size_t j = i + 1; j < stops.size() && (j - i) <= max_span; ++j) {
                int dist = catalogue_.GetDistanceBetweenStops(
                    stops[j-1]->name, stops[j]->name);
                if (dist == 0) break;
                
                accumulated_distance += dist;
                double travel_time = CalculateTravelTime(accumulated_distance);
                int span_count = j - i;
                
                AddBusEdge(stops[i], stops[j], route.bus_number, span_count, travel_time);
            }
        }

        for (int i = static_cast<int>(stops.size()) - 1; i >= 0; --i) {
            int accumulated_distance = 0;
            
            for (int j = i - 1; j >= 0 && (i - j) <= static_cast<int>(max_span); --j) {
                int dist = catalogue_.GetDistanceBetweenStops(
                    stops[j+1]->name, stops[j]->name);
                if (dist == 0) break;
                
                accumulated_distance += dist;
                double travel_time = CalculateTravelTime(accumulated_distance);
                int span_count = i - j;
                
                AddBusEdge(stops[i], stops[j], route.bus_number, span_count, travel_time);
            }
        }
    }
}

void TransportRouter::AddBusEdge(const Stop* from_stop, const Stop* to_stop, 
                                std::string_view bus_number, int span_count, double travel_time) {
    if (!from_stop || !to_stop) return;
    
    graph::Edge<double> bus_edge;
    bus_edge.from = GetBusVertexId(from_stop->name);
    bus_edge.to = GetWaitVertexId(to_stop->name);
    bus_edge.weight = travel_time;
    
    size_t edge_id = graph_->AddEdge(bus_edge);
    edge_data_[edge_id] = {
        std::string(bus_number),
        span_count,
        travel_time,
        from_stop->name,
        to_stop->name
    };
}

double TransportRouter::CalculateTravelTime(int distance_meters) const {
    if (settings_.bus_speed <= 0.0 || distance_meters <= 0) return 0.0;

    double speed_m_per_min = settings_.bus_speed * 1000.0 / 60.0;
    if (speed_m_per_min < 1e-10) return 0.0;
    
    return static_cast<double>(distance_meters) / speed_m_per_min;
}

size_t TransportRouter::GetWaitVertexId(const std::string& stop_name) const {
    auto it = stop_to_wait_vertex_.find(stop_name);
    return it != stop_to_wait_vertex_.end() ? it->second : 0;
}

size_t TransportRouter::GetBusVertexId(const std::string& stop_name) const {
    auto it = stop_to_bus_vertex_.find(stop_name);
    return it != stop_to_bus_vertex_.end() ? it->second : 0;
}

std::optional<RouteInfo> TransportRouter::FindRoute(const std::string& from, const std::string& to) const {
    if (!router_ || !graph_) {
        return std::nullopt;
    }

    size_t from_wait_vertex = GetWaitVertexId(from);
    size_t to_wait_vertex = GetWaitVertexId(to);
    
    if (from_wait_vertex == 0 || to_wait_vertex == 0) {
        return std::nullopt;
    }
    
    if (from_wait_vertex == to_wait_vertex) {
        RouteInfo info;
        info.total_time = 0.0;
        return info;
    }

    auto route = router_->BuildRoute(from_wait_vertex, to_wait_vertex);
    if (!route) {
        return std::nullopt;
    }
    
    return BuildRouteInfo(*route);
}

RouteInfo TransportRouter::BuildRouteInfo(const graph::Router<double>::RouteInfo& route_info) const {
    RouteInfo result;
    result.total_time = route_info.weight;
    
    for (const auto& edge_id : route_info.edges) {
        const auto& data = edge_data_.at(edge_id);
        
        if (!data.bus_name.empty()) {
            RouteItem item;
            item.type = "Bus";
            item.name = data.bus_name;
            item.time = data.time;
            item.peregon_count = data.span_count;
            result.items.push_back(item);
        } else {
            RouteItem item;
            item.type = "Wait";
            item.name = data.from_stop;
            item.time = data.time;
            result.items.push_back(item);
        }
    }
    
    return result;
}