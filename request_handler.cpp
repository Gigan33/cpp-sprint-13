#include "request_handler.h"
#include "map_renderer.h"
#include <algorithm>
#include <sstream>

RequestHandler::RequestHandler(const TransportCatalogue& db, const map_renderer::MapRenderer& renderer)  // Добавляем namespace
    : db_(db), renderer_(renderer) {
}

std::optional<BusRouteInfo> RequestHandler::GetBusInfo(const std::string& bus_number) const {
    const BusRoute* route = db_.GetBusRoute(bus_number);
    if (!route) {
        return std::nullopt;
    }
    
    return db_.GetBusRouteInfo(bus_number);
}

std::optional<std::set<std::string_view>> RequestHandler::GetStopInfo(const std::string& stop_name) const {
    const Stop* stop = db_.GetStop(stop_name);
    if (!stop) {
        return std::nullopt;
    }
    
    return db_.GetBusesForStop(stop_name);
}

std::string RequestHandler::RenderMap() const {
    svg::Document doc = renderer_.RenderMap();
    std::stringstream ss;
    doc.Render(ss);
    return ss.str();
}

void RequestHandler::SetRoutingSettings(const RoutingSettings& settings) {
    TransportCatalogue& non_const_db = const_cast<TransportCatalogue&>(db_);
    non_const_db.SetRoutingSettings(settings);
    router_ = std::make_unique<TransportRouter>(db_);
    router_->SetRoutingSettings(settings);
    router_->BuildGraph();
    router_initialized_ = true;
}

std::optional<RouteInfo> RequestHandler::GetRouteInfo(const std::string& from, const std::string& to) const {
    if (!HasStop(from) || !HasStop(to)) {
        return std::nullopt;
    }
    
    if (!router_initialized_ || !router_) {
        return std::nullopt;
    }
    
    return router_->FindRoute(from, to);
}

bool RequestHandler::HasStop(const std::string& stop_name) const {
    return db_.GetStop(stop_name) != nullptr;
}

bool RequestHandler::HasBus(const std::string& bus_number) const {
    return db_.GetBusRoute(bus_number) != nullptr;
}

std::vector<const BusRoute*> RequestHandler::GetAllBuses() const {
    return db_.GetBusRoutes();
}

std::vector<const Stop*> RequestHandler::GetAllStops() const {
    return db_.GetStops();
}