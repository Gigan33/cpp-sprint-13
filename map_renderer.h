#pragma once

#include "transport_catalogue.h"
#include "svg.h"
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <cmath>
#include <optional>
#include <tuple>
#include <iostream> 


namespace map_renderer {

class SphereProjector {
public:
    SphereProjector(double min_lat, double max_lat, double min_lon, double max_lon,
                   double width, double height, double padding)
        : min_lat_(min_lat), max_lat_(max_lat), min_lon_(min_lon), max_lon_(max_lon),
          width_(width), height_(height), padding_(padding) {

        double map_width = max_lon_ - min_lon_;
        double map_height = max_lat_ - min_lat_;

        double x_ratio = (width_ - 2 * padding_) / map_width;
        double y_ratio = (height_ - 2 * padding_) / map_height;
        scale_ = std::min(x_ratio, y_ratio);
    }
    
    svg::Point operator()(double lat, double lon) const {
        double x = padding_ + (lon - min_lon_) * scale_;
        double y = padding_ + (max_lat_ - lat) * scale_; 
        
        return {x, y};
    }
    
private:
    double min_lat_, max_lat_, min_lon_, max_lon_;
    double width_, height_, padding_;
    double scale_;
};

struct RenderSettings {
    double width = 1200.0;
    double height = 1200.0;
    double padding = 50.0;
    double line_width = 14.0;
    double stop_radius = 5.0;
    int bus_label_font_size = 20;
    svg::Point bus_label_offset{7.0, 15.0};
    int stop_label_font_size = 20;
    svg::Point stop_label_offset{7.0, -3.0};
    svg::Color underlayer_color{"white"};
    double underlayer_width = 3.0;
    std::vector<svg::Color> color_palette{"green", "orange", "red"};
};

class MapRenderer {
public:
    MapRenderer(const TransportCatalogue& catalogue, const RenderSettings& settings);
    
    svg::Document RenderMap() const;

private:
    const TransportCatalogue& catalogue_;
    RenderSettings settings_;

    std::vector<const BusRoute*> GetSortedBusRoutes() const;
    std::unordered_set<const Stop*> GetStopsUsedInRoutes() const;
    std::vector<const Stop*> GetSortedStopsUsedInRoutes() const; 

    SphereProjector CreateProjector() const;

    void RenderBusLines(svg::Document& doc, const SphereProjector& projector, 
                       const std::vector<const BusRoute*>& routes) const;
    void RenderBusLabels(svg::Document& doc, const SphereProjector& projector,
                        const std::vector<const BusRoute*>& routes) const;
    void RenderStopPoints(svg::Document& doc, const SphereProjector& projector,
                         const std::vector<const Stop*>& stops) const;  
    void RenderStopLabels(svg::Document& doc, const SphereProjector& projector,
                         const std::vector<const Stop*>& stops) const;  
};

} 