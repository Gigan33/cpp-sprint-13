#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <set>
#include <unordered_set>
#include <deque>
#include "geo.h"

// Добавляем структуру для настроек маршрутизации
struct RoutingSettings {
    int bus_wait_time = 0;      // время ожидания автобуса в минутах
    double bus_speed = 0.0;      // скорость автобуса в км/ч
};

// Добавляем структуры для информации о маршруте
struct RouteItem {
    std::string type;           // "Wait" или "Bus"
    std::string name;           // stop_name для Wait, bus_name для Bus
    double time = 0.0;          // время в минутах
    int peregon_count = 0;      // количество перегонов (только для Bus)
};

struct RouteInfo {
    double total_time = 0.0;
    std::vector<RouteItem> items;
};

struct Stop {
    std::string name;
    Coordinates coordinates = {0.0, 0.0};  // Явная инициализация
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
    std::vector<std::pair<const Stop*, const Stop*>> edges; // пары остановок с расстояниями
};

struct BusRouteInfo {
    size_t stops_count = 0;
    size_t unique_stops_count = 0;
    double route_length = 0.0;
    double curvature = 0.0;
};

class TransportCatalogue {
public:
    void AddStop(std::string name, Coordinates coordinates);
    const Stop* GetStop(std::string_view name) const;
    
    void AddBusRoute(std::string bus_number, const std::vector<std::string>& stop_names, bool is_circular);
    const BusRoute* GetBusRoute(std::string_view bus_number) const;

    void SetDistanceBetweenStops(std::string_view from, std::string_view to, int distance);
    int GetDistanceBetweenStops(std::string_view from, std::string_view to) const;
    
    // Добавляем методы для прямого получения расстояния по указателям
    int GetDirectDistance(const Stop* from, const Stop* to) const;

    BusRouteInfo GetBusRouteInfo(std::string_view bus_number) const;
    std::set<std::string_view> GetBusesForStop(std::string_view stop_name) const;

    double CalculateGeographicDistance(const Stop& stop1, const Stop& stop2) const;

    const std::deque<BusRoute>& GetAllRoutes() const { return bus_routes_storage_; }
    const std::deque<Stop>& GetAllStops() const { return stops_storage_; }

    std::vector<const BusRoute*> GetBusRoutes() const;
    std::vector<const Stop*> GetStops() const;
    
    // Добавляем методы для работы с настройками маршрутизации
    const RoutingSettings& GetRoutingSettings() const { return routing_settings_; }
    void SetRoutingSettings(const RoutingSettings& settings) { routing_settings_ = settings; }
    
    // Добавляем методы для работы с вершинами графа
    void SetVertexIds(const std::string& stop_name, size_t wait_id, size_t bus_id);
    std::pair<size_t, size_t> GetVertexIds(std::string_view stop_name) const;
    
    // Добавляем метод для получения всех рёбер маршрутов
    std::vector<std::tuple<const Stop*, const Stop*, int, std::string_view>> 
    GetRouteEdges() const;

private:
    std::deque<Stop> stops_storage_;
    std::deque<BusRoute> bus_routes_storage_;
    std::deque<std::string> string_storage_;
    
    std::unordered_map<std::string_view, Stop*> stops_;
    std::unordered_map<std::string_view, BusRoute*> bus_routes_;

    std::unordered_map<const Stop*, std::unordered_map<const Stop*, int>> distances_;
    
    // Добавляем поле для настроек маршрутизации
    RoutingSettings routing_settings_;
    
    // Добавляем маппинг остановок на вершины графа
    std::unordered_map<std::string_view, std::pair<size_t, size_t>> stop_to_vertices_;
    
    void CalculateRouteStats(BusRoute& route);
    
    std::string_view StoreString(std::string str);
};