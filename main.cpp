#include "json_reader.h"
#include "transport_catalogue.h"
#include "map_renderer.h"
#include "request_handler.h"
#include <iostream>

using namespace std;

int main() {
    TransportCatalogue catalogue;
    map_renderer::RenderSettings render_settings;
    map_renderer::MapRenderer renderer(catalogue, render_settings);
    RequestHandler handler(catalogue, renderer);
    
    JsonReader reader(catalogue, renderer, handler);
    
    json::Document doc = json::Load(cin);
    reader.ProcessInput(doc);
    
    return 0;
}