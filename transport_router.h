// transport_router.h
#pragma once

#include "transport_catalogue.h"
#include "graph.h"
#include "router.h"
#include <optional>
#include <memory>
#include <unordered_map>
#include <string>

class TransportRouter {
public:
    explicit TransportRouter(const TransportCatalogue& catalogue);
    
    // Установка настроек маршрутизации
    void SetRoutingSettings(const RoutingSettings& settings);
    
    // Построение графа
    void BuildGraph();
    
    // Поиск маршрута
    std::optional<RouteInfo> FindRoute(const std::string& from, const std::string& to) const;
    
    // Проверка, построен ли граф
    bool IsGraphBuilt() const { return graph_ != nullptr; }
    
private:
    struct VertexInfo {
        std::string stop_name;
        bool is_wait; // true - вершина ожидания, false - вершина поездки
    };
    
    struct EdgeData {
        std::string bus_name;
        int span_count = 0;
        double time = 0.0;
        std::string from_stop;
        std::string to_stop;
    };
    
    const TransportCatalogue& catalogue_;
    RoutingSettings settings_;
    
    std::unique_ptr<graph::DirectedWeightedGraph<double>> graph_;
    std::unique_ptr<graph::Router<double>> router_;
    
    // Маппинги
    std::unordered_map<size_t, VertexInfo> vertex_info_;
    std::unordered_map<size_t, EdgeData> edge_data_;
    std::unordered_map<std::string, size_t> stop_to_wait_vertex_;
    std::unordered_map<std::string, size_t> stop_to_bus_vertex_;
    
    // Вспомогательные методы - ОБЪЯВЛЯЕМ ТОЛЬКО ОДИН РАЗ!
    void AddWaitEdge(size_t wait_vertex, size_t bus_vertex, const std::string& stop_name);
    void AddBusEdges();
    void AddBusEdgeForRoute(const BusRoute& route);
    void AddBusEdge(const Stop* from_stop, const Stop* to_stop, 
                   std::string_view bus_number, int span_count, double travel_time);
    
    // Преобразование пути в RouteInfo
    RouteInfo BuildRouteInfo(const graph::Router<double>::RouteInfo& route_info) const;
    
    // Вспомогательные методы для конвертации
    size_t GetWaitVertexId(const std::string& stop_name) const;
    size_t GetBusVertexId(const std::string& stop_name) const;
    
    // Расчет времени поездки
    double CalculateTravelTime(int distance_meters) const;
};