#include "Project.h"

#include "ImageData/Image.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

// OpenFlights stores one CSV record per line. Quoting preserves commas in names.
std::vector<std::string> splitRecord(const std::string& line) {
    std::vector<std::string> fields(1);
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char character = line[i];
        if (character == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                fields.back() += '"';
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (character == ',' && !quoted) {
            fields.emplace_back();
        } else if (character != '\r') {
            fields.back() += character;
        }
    }
    return quoted ? std::vector<std::string>{} : fields;
}

bool readCoordinate(const std::string& field, double limit, double& value) {
    std::istringstream input(field);
    char extra;
    return (input >> value) && !(input >> extra) && std::isfinite(value)
        && std::abs(value) <= limit;
}

std::ifstream openData(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Could not open data file: " + filename);
    }
    return input;
}

struct Pixel {
    int x;
    int y;
};

// Integer line rasterization handles steep and vertical edges.
void drawLine(Image& image, Pixel start, Pixel end, const cs225::HSLAPixel& color) {
    const int dx = std::abs(end.x - start.x);
    const int dy = -std::abs(end.y - start.y);
    const int stepX = start.x < end.x ? 1 : -1;
    const int stepY = start.y < end.y ? 1 : -1;
    int error = dx + dy;
    while (true) {
        if (start.x >= 0 && start.x < static_cast<int>(image.width())) {
            image.getPixel(start.x, start.y) = color;
        }
        if (start.x == end.x && start.y == end.y) {
            return;
        }
        const int twiceError = 2 * error;
        if (twiceError >= dy) {
            error += dy;
            start.x += stepX;
        }
        if (twiceError <= dx) {
            error += dx;
            start.y += stepY;
        }
    }
}

} // namespace

void Project::buildGraph(const std::string& airportFile, const std::string& routeFile) {
    auto airportInput = openData(airportFile);
    auto routeInput = openData(routeFile);
    Project loaded;
    std::string line;

    while (std::getline(airportInput, line)) {
        const auto fields = splitRecord(line);
        if (fields.size() < 8) {
            continue;
        }
        const auto& code = fields[4].size() == 3 ? fields[4] : fields[5];
        Coordinates point{};
        if ((code.size() == 3 || code.size() == 4)
            && readCoordinate(fields[6], 90.0, point.latitude)
            && readCoordinate(fields[7], 180.0, point.longitude)
            && loaded.airports.emplace(code, point).second) {
            loaded.routes.insertVertex(code);
        }
    }
    if (loaded.airports.empty()) {
        throw std::runtime_error("No valid airport records in: " + airportFile);
    }

    bool hasRouteRecords = false;
    while (std::getline(routeInput, line)) {
        const auto fields = splitRecord(line);
        if (fields.size() < 9 || fields[7].empty()
            || fields[7].find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        hasRouteRecords = true;
        const auto& from = fields[2];
        const auto& to = fields[4];
        if (fields[7] == "0" && loaded.hasAirport(from) && loaded.hasAirport(to)
            && loaded.routes.insertEdge(from, to)) {
            loaded.routes.setEdgeWeight(from, to,
                distanceMeters(loaded.airports.at(from), loaded.airports.at(to)));
        }
    }
    if (!hasRouteRecords) {
        throw std::runtime_error("No valid route records in: " + routeFile);
    }
    if (airportInput.bad() || routeInput.bad()) {
        throw std::runtime_error("An error occurred while reading the flight data.");
    }
    *this = std::move(loaded);
}

bool Project::hasAirport(const Vertex& code) const {
    return routes.vertexExists(code);
}

int Project::distanceMeters(const Coordinates& from, const Coordinates& to) {
    constexpr double radiansPerDegree = 0.017453292519943295;
    constexpr double earthRadiusMeters = 6371008.8;
    const double latitude = (to.latitude - from.latitude) * radiansPerDegree / 2;
    const double longitude = (to.longitude - from.longitude) * radiansPerDegree / 2;
    const double a = std::pow(std::sin(latitude), 2)
        + std::cos(from.latitude * radiansPerDegree)
        * std::cos(to.latitude * radiansPerDegree) * std::pow(std::sin(longitude), 2);
    return static_cast<int>(std::lround(2 * earthRadiusMeters
        * std::asin(std::sqrt(std::max(0.0, std::min(1.0, a))))));
}

Route Project::makeRoute(const Vertex& source, const Vertex& destination,
                         const Parents& parents) const {
    Route route;
    Vertex airport = destination;
    route.airports.push_back(airport);
    while (airport != source) {
        const auto& previous = parents.at(airport);
        route.meters += routes.getEdgeWeight(previous, airport);
        route.airports.push_back(previous);
        airport = previous;
    }
    std::reverse(route.airports.begin(), route.airports.end());
    return route;
}

Route Project::fewestStops(const Vertex& source, const Vertex& destination) const {
    if (!hasAirport(source) || !hasAirport(destination)) {
        return {};
    }

    Parents parents{{source, source}};
    std::queue<Vertex> frontier;
    frontier.push(source);
    while (!frontier.empty()) {
        const Vertex current = frontier.front();
        frontier.pop();
        if (current == destination) {
            return makeRoute(source, destination, parents);
        }
        auto neighbors = routes.getAdjacent(current);
        std::sort(neighbors.begin(), neighbors.end());
        for (const auto& next : neighbors) {
            if (parents.emplace(next, current).second) {
                frontier.push(next);
            }
        }
    }
    return {};
}

Route Project::shortestDistance(const Vertex& source, const Vertex& destination) const {
    if (!hasAirport(source) || !hasAirport(destination)) {
        return {};
    }

    using Candidate = std::pair<long long, Vertex>;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> frontier;
    Parents parents;
    std::unordered_map<Vertex, long long> distances{{source, 0}};
    frontier.emplace(0, source);

    while (!frontier.empty()) {
        const Candidate current = frontier.top();
        frontier.pop();
        const auto& airport = current.second;
        if (current.first != distances.at(airport)) {
            continue;
        }
        if (airport == destination) {
            return makeRoute(source, destination, parents);
        }
        for (const auto& next : routes.getAdjacent(airport)) {
            const auto meters = current.first + routes.getEdgeWeight(airport, next);
            const auto known = distances.find(next);
            if (known == distances.end() || meters < known->second) {
                distances[next] = meters;
                parents[next] = airport;
                frontier.emplace(meters, next);
            }
        }
    }
    return {};
}

void Project::mapProjection(const std::string& filename) const {
    Image image;
    if (!image.readFromFile("data/newmap.png") || image.width() == 0 || image.height() == 0) {
        throw std::runtime_error("Could not load data/newmap.png. Run from the repository root.");
    }
    const int width = static_cast<int>(image.width());
    const int height = static_cast<int>(image.height());
    const auto project = [width, height](const Coordinates& point) {
        return Pixel{
            static_cast<int>(std::lround((point.longitude + 180) * (width - 1) / 360)),
            static_cast<int>(std::lround((90 - point.latitude) * (height - 1) / 180))
        };
    };

    const cs225::HSLAPixel routeColor(306, 1, 0.6);
    for (const auto& edge : routes.getEdges()) {
        const Pixel from = project(airports.at(edge.source));
        Pixel to = project(airports.at(edge.dest));
        if (std::abs(to.x - from.x) > width / 2) {
            const int offset = to.x > from.x ? -width : width;
            to.x += offset;
            drawLine(image, {from.x - offset, from.y}, {to.x - offset, to.y}, routeColor);
        }
        drawLine(image, from, to, routeColor);
    }

    const cs225::HSLAPixel airportColor(42, 1, 0.6);
    for (const auto& entry : airports) {
        const auto point = project(entry.second);
        for (int y = std::max(0, point.y - 1); y <= std::min(height - 1, point.y + 1); ++y) {
            for (int x = std::max(0, point.x - 1); x <= std::min(width - 1, point.x + 1); ++x) {
                image.getPixel(x, y) = airportColor;
            }
        }
    }
    if (!image.writeToFile(filename)) {
        throw std::runtime_error("Could not write map: " + filename);
    }
}
