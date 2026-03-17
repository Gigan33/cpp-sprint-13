#include "map_renderer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using namespace std;

namespace map_renderer {

MapRenderer::MapRenderer(const TransportCatalogue& catalogue, const RenderSettings& settings)
    : catalogue_(catalogue), settings_(settings) {
}

svg::Document MapRenderer::RenderMap() const {
    svg::Document doc;
    
    auto routes = GetSortedBusRoutes();
    auto stops = GetSortedStopsUsedInRoutes(); 
    
    if (routes.empty() || stops.empty()) {
        return doc;
    }

    auto projector = CreateProjector();

    RenderBusLines(doc, projector, routes);
    RenderBusLabels(doc, projector, routes);
    RenderStopPoints(doc, projector, stops);
    RenderStopLabels(doc, projector, stops);
    
    return doc;
}

SphereProjector MapRenderer::CreateProjector() const {
    auto stops = GetStopsUsedInRoutes();
    
    if (stops.empty()) {
        return SphereProjector(0, 0, 0, 0, settings_.width, settings_.height, settings_.padding);
    }
    
    double min_lat = numeric_limits<double>::max();
    double max_lat = numeric_limits<double>::lowest();
    double min_lon = numeric_limits<double>::max();
    double max_lon = numeric_limits<double>::lowest();
    
    for (const auto& stop : stops) {
        min_lat = min(min_lat, stop->coordinates.lat);
        max_lat = max(max_lat, stop->coordinates.lat);
        min_lon = min(min_lon, stop->coordinates.lng);
        max_lon = max(max_lon, stop->coordinates.lng);
    }
    
    return SphereProjector(min_lat, max_lat, min_lon, max_lon,
                          settings_.width, settings_.height, settings_.padding);
}

void MapRenderer::RenderBusLines(svg::Document& doc, const SphereProjector& projector, 
                                const vector<const BusRoute*>& routes) const {
    if (routes.empty()) return;
    
    for (size_t i = 0; i < routes.size(); ++i) {
        const auto& route = routes[i];
        
        if (route->stops.size() < 2) continue;
        
        svg::Polyline line;

        for (const auto& stop : route->stops) {
            auto point = projector(stop->coordinates.lat, stop->coordinates.lng);
            line.AddPoint(point);
        }

        if (!route->is_circular) {
            for (auto it = route->stops.rbegin() + 1; it != route->stops.rend(); ++it) {
                auto point = projector((*it)->coordinates.lat, (*it)->coordinates.lng);
                line.AddPoint(point);
            }
        }

        const auto& color = settings_.color_palette[i % settings_.color_palette.size()];
        line.SetStrokeColor(color)
            .SetStrokeWidth(settings_.line_width)
            .SetFillColor("none")
            .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
            .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);
        
        doc.Add(move(line));
    }
}

vector<const BusRoute*> MapRenderer::GetSortedBusRoutes() const {
    auto routes = catalogue_.GetBusRoutes();
    sort(routes.begin(), routes.end(), 
        [](const BusRoute* a, const BusRoute* b) {
            return a->bus_number < b->bus_number;
        });
    return routes;
}

unordered_set<const Stop*> MapRenderer::GetStopsUsedInRoutes() const {
    unordered_set<const Stop*> stops;
    auto routes = catalogue_.GetBusRoutes();
    
    for (const auto& route : routes) {
        for (const auto& stop : route->stops) {
            stops.insert(stop);
        }
    }
    
    return stops;
}

vector<const Stop*> MapRenderer::GetSortedStopsUsedInRoutes() const {
    auto stops_set = GetStopsUsedInRoutes();
    vector<const Stop*> stops(stops_set.begin(), stops_set.end());
    sort(stops.begin(), stops.end(), 
        [](const Stop* a, const Stop* b) {
            return a->name < b->name;
        });
    return stops;
}

void MapRenderer::RenderBusLabels(svg::Document& doc, const SphereProjector& projector,
                                 const vector<const BusRoute*>& routes) const {
    for (size_t i = 0; i < routes.size(); ++i) {
        const auto& route = routes[i];
        if (route->stops.empty()) continue;
        
        const auto& color = settings_.color_palette[i % settings_.color_palette.size()];

        auto first_stop_point = projector(route->stops.front()->coordinates.lat, 
                                         route->stops.front()->coordinates.lng);

        svg::Text background_base;
        background_base.SetPosition(first_stop_point)
                      .SetOffset(settings_.bus_label_offset)
                      .SetFontSize(settings_.bus_label_font_size)
                      .SetFontFamily("Verdana")
                      .SetFontWeight("bold")
                      .SetData(string(route->bus_number))
                      .SetFillColor(settings_.underlayer_color)
                      .SetStrokeColor(settings_.underlayer_color)
                      .SetStrokeWidth(settings_.underlayer_width)
                      .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
                      .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

        svg::Text text_base;
        text_base.SetPosition(first_stop_point)
                .SetOffset(settings_.bus_label_offset)
                .SetFontSize(settings_.bus_label_font_size)
                .SetFontFamily("Verdana")
                .SetFontWeight("bold")
                .SetData(string(route->bus_number))
                .SetFillColor(color);

        doc.Add(background_base);
        doc.Add(text_base);
        
        if (!route->is_circular && route->stops.back() != route->stops.front()) {
            auto last_stop_point = projector(route->stops.back()->coordinates.lat,
                                            route->stops.back()->coordinates.lng);

            svg::Text last_background;
            last_background.SetPosition(last_stop_point)
                          .SetOffset(settings_.bus_label_offset)
                          .SetFontSize(settings_.bus_label_font_size)
                          .SetFontFamily("Verdana")
                          .SetFontWeight("bold")
                          .SetData(string(route->bus_number))
                          .SetFillColor(settings_.underlayer_color)
                          .SetStrokeColor(settings_.underlayer_color)
                          .SetStrokeWidth(settings_.underlayer_width)
                          .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
                          .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

            svg::Text last_text;
            last_text.SetPosition(last_stop_point)
                    .SetOffset(settings_.bus_label_offset)
                    .SetFontSize(settings_.bus_label_font_size)
                    .SetFontFamily("Verdana")
                    .SetFontWeight("bold")
                    .SetData(string(route->bus_number))
                    .SetFillColor(color);
            
            doc.Add(move(last_background));
            doc.Add(move(last_text));
        }
    }
}



void MapRenderer::RenderStopLabels(svg::Document& doc, const SphereProjector& projector,
                                  const vector<const Stop*>& stops) const {
    for (const auto& stop : stops) {
        auto point = projector(stop->coordinates.lat, stop->coordinates.lng);

        svg::Text background;
        background.SetPosition(point)
                 .SetOffset(settings_.stop_label_offset)
                 .SetFontSize(settings_.stop_label_font_size)
                 .SetFontFamily("Verdana")
                 .SetData(string(stop->name))
                 .SetFillColor(settings_.underlayer_color)
                 .SetStrokeColor(settings_.underlayer_color)
                 .SetStrokeWidth(settings_.underlayer_width)
                 .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
                 .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

        svg::Text text;
        text.SetPosition(point)
            .SetOffset(settings_.stop_label_offset)
            .SetFontSize(settings_.stop_label_font_size)
            .SetFontFamily("Verdana")
            .SetData(string(stop->name))
            .SetFillColor("black");
        
        doc.Add(move(background));
        doc.Add(move(text));
    }
}

void MapRenderer::RenderStopPoints(svg::Document& doc, const SphereProjector& projector,
                                  const vector<const Stop*>& stops) const {
    for (const auto& stop : stops) {
        auto point = projector(stop->coordinates.lat, stop->coordinates.lng);
        
        svg::Circle circle;
        circle.SetCenter(point)
              .SetRadius(settings_.stop_radius)
              .SetFillColor("white");
        
        doc.Add(move(circle));
    }
}

} 