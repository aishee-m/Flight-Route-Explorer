#pragma once

#include "Graph/graph.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

struct Route {
    std::vector<Vertex> airports;
    long long meters = 0;

    bool found() const { return !airports.empty(); }
    std::size_t legs() const { return found() ? airports.size() - 1 : 0; }
    std::size_t stops() const { return legs() > 0 ? legs() - 1 : 0; }
};

class Project {
public:
    void buildGraph(const std::string& airportFile, const std::string& routeFile);
    Route fewestStops(const Vertex& source, const Vertex& destination) const;
    Route shortestDistance(const Vertex& source, const Vertex& destination) const;
    bool hasAirport(const Vertex& code) const;
    void mapProjection(const std::string& filename) const;

private:
    struct Coordinates {
        double latitude;
        double longitude;
    };

    using Parents = std::unordered_map<Vertex, Vertex>;

    static int distanceMeters(const Coordinates& from, const Coordinates& to);
    Route makeRoute(const Vertex& source, const Vertex& destination,
                    const Parents& parents) const;

    Graph routes{true, true};
    std::unordered_map<Vertex, Coordinates> airports;
};
