#include "Project.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

const char* const airportData = "data/airports.txt";
const char* const routeData = "data/routes.txt";
const char* const defaultMap = "output-worldmap.png";

Vertex airportCode(const Project& project, Vertex code) {
    std::transform(code.begin(), code.end(), code.begin(),
        [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
    if (!project.hasAirport(code)) {
        throw std::runtime_error("Unknown airport code: " + code);
    }
    return code;
}

void printRoute(const char* label, const Route& route) {
    std::cout << label << ": ";
    if (!route.found()) {
        std::cout << "No route found.\n";
        return;
    }
    for (std::size_t i = 0; i < route.airports.size(); ++i) {
        std::cout << (i == 0 ? "" : " -> ") << route.airports[i];
    }
    std::cout << " | " << route.legs() << (route.legs() == 1 ? " leg | " : " legs | ")
              << route.stops() << (route.stops() == 1 ? " stop | " : " stops | ")
              << std::fixed << std::setprecision(1) << route.meters / 1000.0 << " km\n";
}

void writeMap(const Project& project, const std::string& output) {
    project.mapProjection(output);
    std::cout << "Wrote " << output << '\n';
}

int interactive() {
    std::string airports, routes, from, to, choice;
    std::cout << "Airport CSV [" << airportData << "]: ";
    if (!std::getline(std::cin, airports)) {
        return 0;
    }
    std::cout << "Route CSV [" << routeData << "]: ";
    if (!std::getline(std::cin, routes)) {
        return 0;
    }

    Project project;
    project.buildGraph(airports.empty() ? airportData : airports,
                       routes.empty() ? routeData : routes);

    std::cout << "Source airport code: ";
    if (!(std::cin >> from)) {
        return 0;
    }
    const auto source = airportCode(project, from);
    std::cout << "Destination airport code: ";
    if (!(std::cin >> to)) {
        return 0;
    }
    const auto destination = airportCode(project, to);

    while (true) {
        std::cout << "\n1. Fewest stops\n2. Shortest distance\n3. Export network map"
                     "\n4. Run all three\n5. Exit\nChoice: ";
        if (!(std::cin >> choice) || choice == "5") {
            return 0;
        }
        if (choice == "1" || choice == "4") {
            printRoute("Fewest stops", project.fewestStops(source, destination));
        }
        if (choice == "2" || choice == "4") {
            printRoute("Shortest distance", project.shortestDistance(source, destination));
        }
        if (choice == "3" || choice == "4") {
            writeMap(project, defaultMap);
        }
        if (choice != "1" && choice != "2" && choice != "3" && choice != "4") {
            std::cout << "Enter a number from 1 to 5.\n";
        }
    }
}

void usage(std::ostream& output) {
    output << "Usage:\n"
              "  flightmap\n"
              "  flightmap compare FROM TO [AIRPORTS_CSV ROUTES_CSV]\n"
              "  flightmap map [OUTPUT_PNG [AIRPORTS_CSV ROUTES_CSV]]\n";
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 1) {
            return interactive();
        }
        const std::string command = argv[1];
        if (command == "--help" || command == "-h") {
            usage(std::cout);
            return 0;
        }

        Project project;
        if (command == "compare" && (argc == 4 || argc == 6)) {
            project.buildGraph(argc == 6 ? argv[4] : airportData, argc == 6 ? argv[5] : routeData);
            const auto source = airportCode(project, argv[2]);
            const auto destination = airportCode(project, argv[3]);
            printRoute("Fewest stops", project.fewestStops(source, destination));
            printRoute("Shortest distance", project.shortestDistance(source, destination));
            return 0;
        }
        if (command == "map" && (argc == 2 || argc == 3 || argc == 5)) {
            project.buildGraph(argc == 5 ? argv[3] : airportData, argc == 5 ? argv[4] : routeData);
            writeMap(project, argc >= 3 ? argv[2] : defaultMap);
            return 0;
        }

        usage(std::cerr);
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
