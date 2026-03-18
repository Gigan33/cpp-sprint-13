#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <set>
#include <unordered_set>
#include <deque>
#include <optional>
#include <memory>
#include "geo.h"
#include "graph.h"
#include "router.h"

struct RoutingSettings {
    int bus_wait_time = 0;     
    double bus_speed = 0.0;      
};

struct RouteItem {
    std::string type;       
    std::string name;          
    double time = 0.0;          
    int peregon_count = 0;    
};

struct RouteInfo {
    double total_time = 0.0;
    std::vector<RouteItem> items;
};

struct Stop {
    std::string name;
    Coordinates coordinates = {0.0, 0.0}; 
    std::unordered_set<std::string_view> buses;
    size_t wait_vertex_id = 0;
    size_t bus_vertex_id = 0;
};

struct BusRoute {
    std::string_view bus_number;
    std::vector<const Stop*> stops;
    bool is_circular;
    double route_length = 0.0;
    double geographic_length = 0.0;  
    size_t unique_stops_count = 0;
    size_t stops_count = 0;          
    double curvature = 0.0;
    std::vector<std::pair<const Stop*, const Stop*>> edges; 
};

struct BusRouteInfo {
    size_t stops_count = 0;
    size_t unique_stops_count = 0;
    double route_length = 0.0;
    double curvature = 0.0;
};

class TransportCatalogue {
public:
    static constexpr size_t MAX_STOPS = 100;
    static constexpr size_t MAX_BUSES = 100;
    static constexpr size_t MAX_STOPS_IN_ROUTE = 100;
    
    void AddStop(std::string name, Coordinates coordinates);
    const Stop* GetStop(std::string_view name) const;
    
    void AddBusRoute(std::string bus_number, const std::vector<std::string>& stop_names, bool is_circular);
    const BusRoute* GetBusRoute(std::string_view bus_number) const;

    void SetDistanceBetweenStops(std::string_view from, std::string_view to, int distance);
    int GetDistanceBetweenStops(std::string_view from, std::string_view to) const;

    int GetDirectDistance(const Stop* from, const Stop* to) const;

    BusRouteInfo GetBusRouteInfo(std::string_view bus_number) const;
    std::set<std::string_view> GetBusesForStop(std::string_view stop_name) const;

    double CalculateGeographicDistance(const Stop& stop1, const Stop& stop2) const;

    const std::deque<BusRoute>& GetAllRoutes() const { return bus_routes_storage_; }
    const std::deque<Stop>& GetAllStops() const { return stops_storage_; }

    std::vector<const BusRoute*> GetBusRoutes() const;
    std::vector<const Stop*> GetStops() const;

    const RoutingSettings& GetRoutingSettings() const { return routing_settings_; }
    void SetRoutingSettings(const RoutingSettings& settings) { routing_settings_ = settings; }

    void SetVertexIds(const std::string& stop_name, size_t wait_id, size_t bus_id);
    std::pair<size_t, size_t> GetVertexIds(std::string_view stop_name) const;

    std::vector<std::tuple<const Stop*, const Stop*, int, std::string_view>> 
    GetRouteEdges() const;

    size_t GetStopCount() const { return stops_storage_.size(); }
    size_t GetBusCount() const { return bus_routes_storage_.size(); }

private:
    std::deque<Stop> stops_storage_;
    std::deque<BusRoute> bus_routes_storage_;
    std::deque<std::string> string_storage_;
    
    std::unordered_map<std::string_view, Stop*> stops_;
    std::unordered_map<std::string_view, BusRoute*> bus_routes_;

    std::unordered_map<const Stop*, std::unordered_map<const Stop*, int>> distances_;

    RoutingSettings routing_settings_;

    std::unordered_map<std::string_view, std::pair<size_t, size_t>> stop_to_vertices_;
    
    void CalculateRouteStats(BusRoute& route);
    
    std::string_view StoreString(std::string str);
};