#include "transport_catalogue.h"
#include <cmath>
#include <set>
#include <algorithm>

std::string_view TransportCatalogue::StoreString(std::string str) {
    string_storage_.push_back(std::move(str));
    return string_storage_.back();
}

void TransportCatalogue::AddStop(std::string name, Coordinates coordinates) {
    std::string_view name_view = StoreString(std::move(name));
    
    stops_storage_.push_back({std::string(name_view), coordinates, {}});
    Stop* new_stop = &stops_storage_.back();
    stops_[new_stop->name] = new_stop;
}

void TransportCatalogue::SetDistanceBetweenStops(std::string_view from, std::string_view to, int distance) {
    auto from_it = stops_.find(from);
    auto to_it = stops_.find(to);
    
    if (from_it != stops_.end() && to_it != stops_.end()) {
        distances_[from_it->second][to_it->second] = distance;
        if (distances_[to_it->second].count(from_it->second) == 0) {
            distances_[to_it->second][from_it->second] = distance;
        }
    }
}

int TransportCatalogue::GetDistanceBetweenStops(std::string_view from, std::string_view to) const {
    auto from_it = stops_.find(from);
    auto to_it = stops_.find(to);
    
    if (from_it == stops_.end() || to_it == stops_.end()) {
        return 0;
    }
    
    const Stop* from_stop = from_it->second;
    const Stop* to_stop = to_it->second;

    auto from_dist_it = distances_.find(from_stop);
    if (from_dist_it != distances_.end()) {
        auto to_dist_it = from_dist_it->second.find(to_stop);
        if (to_dist_it != from_dist_it->second.end()) {
            return to_dist_it->second;
        }
    }

    auto to_dist_it = distances_.find(to_stop);
    if (to_dist_it != distances_.end()) {
        auto from_dist_it2 = to_dist_it->second.find(from_stop);
        if (from_dist_it2 != to_dist_it->second.end()) {
            return from_dist_it2->second;
        }
    }
    
    return 0;
}

void TransportCatalogue::AddBusRoute(std::string bus_number, 
                                   const std::vector<std::string>& stop_names, 
                                   bool is_circular) {
    std::string_view bus_number_view = StoreString(std::move(bus_number));

    if (bus_routes_.find(bus_number_view) != bus_routes_.end()) {
        auto it = std::find_if(bus_routes_storage_.begin(), bus_routes_storage_.end(),
                              [&](const BusRoute& route) { return route.bus_number == bus_number_view; });
        if (it != bus_routes_storage_.end()) {
            bus_routes_storage_.erase(it);
        }
        bus_routes_.erase(bus_number_view);
    }
    
    BusRoute route;
    route.bus_number = bus_number_view;
    route.is_circular = is_circular;

    for (const auto& stop_name : stop_names) {
        if (auto it = stops_.find(stop_name); it != stops_.end()) {
            route.stops.push_back(it->second);
            it->second->buses.insert(bus_number_view);
        }
    }

    if (!route.stops.empty()) {
        CalculateRouteStats(route);
        bus_routes_storage_.push_back(std::move(route));
        BusRoute* new_route = &bus_routes_storage_.back();
        bus_routes_[new_route->bus_number] = new_route;
    }
}

const Stop* TransportCatalogue::GetStop(std::string_view name) const {
    auto it = stops_.find(name);
    return it != stops_.end() ? it->second : nullptr;
}

const BusRoute* TransportCatalogue::GetBusRoute(std::string_view bus_number) const {
    auto it = bus_routes_.find(bus_number);
    return it != bus_routes_.end() ? it->second : nullptr;
}

void TransportCatalogue::CalculateRouteStats(BusRoute& route) {
    if (route.stops.empty()) return;

    int road_length = 0;
    double geographic_length = 0.0;
    std::set<std::string_view> unique_stops;

    for (const Stop* stop : route.stops) {
        if (stop) {
            unique_stops.insert(stop->name);
        }
    }

    if (route.is_circular) {
        route.stops_count = route.stops.size();
    } else {
        route.stops_count = route.stops.size() * 2 - 1;
    }

    if (route.is_circular) {
        for (size_t i = 0; i < route.stops.size(); ++i) {
            const Stop* current_stop = route.stops[i];
            const Stop* next_stop = route.stops[(i + 1) % route.stops.size()];
            
            if (current_stop && next_stop) {
                road_length += GetDistanceBetweenStops(current_stop->name, next_stop->name);
                geographic_length += CalculateGeographicDistance(*current_stop, *next_stop);
            }
        }
    } else {

        for (size_t i = 0; i < route.stops.size() - 1; ++i) {
            const Stop* current_stop = route.stops[i];
            const Stop* next_stop = route.stops[i + 1];
            
            if (current_stop && next_stop) {
                road_length += GetDistanceBetweenStops(current_stop->name, next_stop->name);
                geographic_length += CalculateGeographicDistance(*current_stop, *next_stop);
            }
        }
        for (size_t i = route.stops.size() - 1; i > 0; --i) {
            const Stop* current_stop = route.stops[i];
            const Stop* prev_stop = route.stops[i - 1];
            
            if (current_stop && prev_stop) {
                road_length += GetDistanceBetweenStops(current_stop->name, prev_stop->name);
                geographic_length += CalculateGeographicDistance(*current_stop, *prev_stop);
            }
        }
    }

    route.route_length = road_length;
    route.geographic_length = geographic_length;
    route.unique_stops_count = unique_stops.size();

    if (geographic_length > 0) {
        route.curvature = road_length / geographic_length;
    } else {
        route.curvature = 0.0;
    }
}

double TransportCatalogue::CalculateGeographicDistance(const Stop& stop1, const Stop& stop2) const {
    const double lat1 = stop1.coordinates.lat;
    const double lng1 = stop1.coordinates.lng;
    const double lat2 = stop2.coordinates.lat;
    const double lng2 = stop2.coordinates.lng;
    
    const double dr = M_PI / 180.0;
    const double R = 6371000.0;
    
    double dlat = (lat2 - lat1) * dr;
    double dlng = (lng2 - lng1) * dr;
    
    double a = sin(dlat/2) * sin(dlat/2) +
               cos(lat1 * dr) * cos(lat2 * dr) *
               sin(dlng/2) * sin(dlng/2);
    double c = 2 * atan2(sqrt(a), sqrt(1-a));
    
    return R * c;
}

BusRouteInfo TransportCatalogue::GetBusRouteInfo(std::string_view bus_number) const {
    BusRouteInfo info;
    const BusRoute* route = GetBusRoute(bus_number);
    
    if (!route) {
        return info;
    }
    
    info.stops_count = route->stops_count;
    info.unique_stops_count = route->unique_stops_count;
    info.route_length = route->route_length;
    info.curvature = route->curvature;
    
    return info;
}

std::set<std::string_view> TransportCatalogue::GetBusesForStop(std::string_view stop_name) const {
    std::set<std::string_view> result;
    const Stop* stop = GetStop(stop_name);
    
    if (stop) {
        result.insert(stop->buses.begin(), stop->buses.end());
    }
    
    return result;
}

std::vector<const BusRoute*> TransportCatalogue::GetBusRoutes() const {
    std::vector<const BusRoute*> routes;
    for (const auto& route : bus_routes_storage_) {
        routes.push_back(&route);
    }
    return routes;
}

std::vector<const Stop*> TransportCatalogue::GetStops() const {
    std::vector<const Stop*> stops;
    for (const auto& stop : stops_storage_) {
        stops.push_back(&stop);
    }
    return stops;
}