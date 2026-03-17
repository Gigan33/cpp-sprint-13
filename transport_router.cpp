#include "transport_router.h"
#include <algorithm>

TransportRouter::TransportRouter(const TransportCatalogue& catalogue)
    : catalogue_(catalogue) {
}

void TransportRouter::SetRoutingSettings(const RoutingSettings& settings) {
    settings_ = settings;
}

void TransportRouter::BuildGraph() {
    // Очищаем предыдущие данные
    vertex_info_.clear();
    edge_data_.clear();
    stop_to_wait_vertex_.clear();
    stop_to_bus_vertex_.clear();
    
    // Получаем все остановки
    const auto& stops = catalogue_.GetAllStops();
    
    // Количество вершин: 2 на каждую остановку (ожидание + поездка)
    size_t vertex_count = stops.size() * 2;
    graph_ = std::make_unique<graph::DirectedWeightedGraph<double>>(vertex_count);
    
    // Создаем вершины и ребра ожидания
    size_t vertex_id = 0;
    for (const auto& stop : stops) {
        // Вершина ожидания
        vertex_info_[vertex_id] = {stop.name, true};
        stop_to_wait_vertex_[stop.name] = vertex_id;
        vertex_id++;
        
        // Вершина поездки
        vertex_info_[vertex_id] = {stop.name, false};
        stop_to_bus_vertex_[stop.name] = vertex_id;
        vertex_id++;
    }
    
    // Добавляем ребра ожидания (WaitEdge) - из вершины ожидания в вершину поездки
    for (const auto& stop : stops) {
        size_t wait_vertex = stop_to_wait_vertex_.at(stop.name);
        size_t bus_vertex = stop_to_bus_vertex_.at(stop.name);
        
        AddWaitEdge(wait_vertex, bus_vertex, stop.name);
    }
    
    // Добавляем ребра пересадки (TransferEdge) - из вершины поездки в вершину ожидания на той же остановке
    for (const auto& stop : stops) {
        size_t bus_vertex = stop_to_bus_vertex_.at(stop.name);
        size_t wait_vertex = stop_to_wait_vertex_.at(stop.name);
        
        // Ребро пересадки (0 времени)
        graph::Edge<double> transfer_edge;
        transfer_edge.from = bus_vertex;
        transfer_edge.to = wait_vertex;
        transfer_edge.weight = 0.0;
        
        size_t edge_id = graph_->AddEdge(transfer_edge);
        edge_data_[edge_id] = {"", 0, 0.0, stop.name, stop.name};
    }
    
    // Добавляем автобусные ребра
    AddBusEdges();
    
    // Создаем маршрутизатор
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
    
    for (const auto& route : routes) {
        AddBusEdgeForRoute(route);
    }
}

void TransportRouter::AddBusEdgeForRoute(const BusRoute& route) {
    const auto& stops = route.stops;
    if (stops.size() < 2) return;
    
    if (route.is_circular) {
        // Для кольцевого маршрута
        size_t n = stops.size();
        
        for (size_t i = 0; i < n; ++i) {
            // Идём по кругу, пока не вернёмся в i
            for (size_t steps = 1; steps < n; ++steps) {
                int accumulated_distance = 0;
                bool valid_route = true;
                
                // Считаем расстояние шаг за шагом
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
        // Для некольцевого маршрута
        // Прямое направление
        for (size_t i = 0; i < stops.size(); ++i) {
            int accumulated_distance = 0;
            
            for (size_t j = i + 1; j < stops.size(); ++j) {
                int dist = catalogue_.GetDistanceBetweenStops(
                    stops[j-1]->name, stops[j]->name);
                if (dist == 0) break;
                
                accumulated_distance += dist;
                double travel_time = CalculateTravelTime(accumulated_distance);
                int span_count = j - i;
                
                AddBusEdge(stops[i], stops[j], route.bus_number, span_count, travel_time);
            }
        }
        
        // Обратное направление
        for (int i = stops.size() - 1; i >= 0; --i) {
            int accumulated_distance = 0;
            
            for (int j = i - 1; j >= 0; --j) {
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
    
    // Защита от деления на ноль и переполнения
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
    
    // Получаем ID вершин
    size_t from_wait_vertex = GetWaitVertexId(from);
    size_t to_wait_vertex = GetWaitVertexId(to);
    
    if (from_wait_vertex == to_wait_vertex) {
        // Одна и та же остановка - возвращаем пустой маршрут
        RouteInfo info;
        info.total_time = 0.0;
        return info;  // ← Возвращаем, а не nullopt!
    }
    
    // Ищем маршрут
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
            // Это автобусное ребро
            RouteItem item;
            item.type = "Bus";
            item.name = data.bus_name;
            item.time = data.time;
            item.peregon_count = data.span_count;
            result.items.push_back(item);
        } else {
            // Это ребро ожидания
            RouteItem item;
            item.type = "Wait";
            item.name = data.from_stop;
            item.time = data.time;
            result.items.push_back(item);
        }
    }
    
    return result;
}