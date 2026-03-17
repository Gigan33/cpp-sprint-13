#pragma once

#include "transport_catalogue.h"
#include "map_renderer.h"
#include "request_handler.h"
#include "json.h"
#include "svg.h"
#include <string>
#include <vector>

class JsonReader {
public:
    JsonReader(TransportCatalogue& catalogue, map_renderer::MapRenderer& renderer, RequestHandler& handler);
    
    void ProcessInput(const json::Document& doc);

private:
    TransportCatalogue& catalogue_;
    map_renderer::MapRenderer& renderer_;
    RequestHandler& handler_;
    
    void ProcessBaseRequests(const json::Array& requests);
    void ProcessStopRequest(const json::Dict& request);
    void ProcessStopDistances(const json::Dict& request);
    void ProcessBusRequest(const json::Dict& request);
    void ProcessRenderSettings(const json::Dict& settings);
    void ProcessRoutingSettings(const json::Dict& settings);
    
    json::Array ProcessStatRequests(const json::Array& requests);
    json::Node ProcessBusStatRequest(const json::Dict& request, int id);
    json::Node ProcessStopStatRequest(const json::Dict& request, int id);
    json::Node ProcessMapStatRequest(int id);
    json::Node ProcessRouteStatRequest(const json::Dict& request, int id);
    
    svg::Color ParseColor(const json::Node& color_node);
};