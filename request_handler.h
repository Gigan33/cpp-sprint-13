// request_handler.h
#pragma once

#include "transport_catalogue.h"
#include "transport_router.h"
#include "map_renderer.h"
#include <optional>
#include <memory>
#include <string>
#include <vector>
#include <sstream>

class RequestHandler {
public:
    RequestHandler(const TransportCatalogue& db, const map_renderer::MapRenderer& renderer);
    
    std::optional<BusRouteInfo> GetBusInfo(const std::string& bus_number) const;
    std::optional<std::set<std::string_view>> GetStopInfo(const std::string& stop_name) const;
    
    std::string RenderMap() const;
    
    void SetRoutingSettings(const RoutingSettings& settings);
    std::optional<RouteInfo> GetRouteInfo(const std::string& from, const std::string& to) const;
    
    bool HasStop(const std::string& stop_name) const;
    bool HasBus(const std::string& bus_number) const;
    
    std::vector<const BusRoute*> GetAllBuses() const;
    std::vector<const Stop*> GetAllStops() const;

private:
    const TransportCatalogue& db_;
    const map_renderer::MapRenderer& renderer_;
    mutable std::unique_ptr<TransportRouter> router_;
    bool router_initialized_ = false;
};