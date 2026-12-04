#include "Project.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        return EXIT_FAILURE;
    }

    const std::string fixtures = argv[1];
    try {
        Project map;
        map.buildGraph(fixtures + "/comparison-airports.csv",
                       fixtures + "/comparison-routes.csv");

        const Route stops = map.fewestStops("AAA", "DDD");
        const Route distance = map.shortestDistance("AAA", "DDD");
        require(stops.airports == std::vector<Vertex>{"AAA", "BBB", "DDD"},
                "BFS should choose two legs through BBB");
        require(distance.airports == std::vector<Vertex>{"AAA", "CCC", "EEE", "DDD"},
                "Dijkstra should choose three shorter legs across the antimeridian");
        require(stops.legs() == 2 && stops.stops() == 1 && distance.stops() == 2,
                "Stop counts should exclude origin and destination");
        require(distance.meters > 444000 && distance.meters < 446000
                    && distance.meters < stops.meters,
                "Distance should use the short crossing of the antimeridian");
        require(!map.fewestStops("DDD", "AAA").found()
                    && !map.shortestDistance("DDD", "AAA").found(),
                "Directed routes should not gain a return leg");
        require(!map.fewestStops("AAA", "XXX").found()
                    && !map.shortestDistance("AAA", "XXX").found(),
                "Unknown airports should not yield a route");

        const auto same = map.shortestDistance("AAA", "AAA");
        require(same.found() && same.legs() == 0 && same.stops() == 0 && same.meters == 0,
                "A same-airport query should return a zero-leg route");
        require(map.fewestStops("AAA", "AAA").airports == same.airports,
                "BFS and Dijkstra should agree on a same-airport query");

        map.buildGraph(fixtures + "/testfile.txt", fixtures + "/routestest.txt");
        require(!map.hasAirport("AAA") && map.hasAirport("AER"),
                "Reloading a project should replace its previous graph");
        bool rejectedMissingFile = false;
        try {
            map.buildGraph(fixtures + "/does-not-exist.csv", fixtures + "/routestest.txt");
        } catch (const std::runtime_error&) {
            rejectedMissingFile = true;
        }
        require(rejectedMissingFile, "A missing input file should fail");
        require(map.hasAirport("AER"), "A failed reload should preserve the previous graph");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
