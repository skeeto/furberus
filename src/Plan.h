#pragma once

#include <array>
#include <random>
#include <string>
#include <vector>

namespace furberus {

struct LatLon {
    double lat = 0.0;  // degrees
    double lon = 0.0;  // degrees
};

struct Polygon {
    std::string id;
    std::string name;
    std::array<float, 4> color{0.2f, 0.9f, 0.3f, 1.0f};
    std::vector<LatLon> vertices;
};

struct Treat {
    std::string id;
    std::string name;
    std::string fromLaId;
    std::string toDaId;
    LatLon launch;
    LatLon target;
    double flightTimeSec = 600.0;
    std::array<float, 4> color{1.0f, 0.2f, 0.9f, 1.0f};
};

struct PointUnit {
    std::string id;
    std::string name;
    double lat = 0.0;
    double lon = 0.0;
};

struct PlanData {
    int version = 1;
    std::string name = "Untitled Plan";
    std::vector<Polygon> lunchAreas;
    std::vector<Polygon> diningAreas;
    std::vector<Treat> treats;
    std::vector<PointUnit> beagisShips;
    std::vector<PointUnit> yippyTooStations;
};

std::string nextId(const std::string& prefix, int n);

// Convex combination of polygon vertices with random Dirichlet-ish weights.
// Clusters near the centroid but provides spread for visual variety.
LatLon randomPointInPolygon(const Polygon& p, std::mt19937& rng);

bool savePlan(const PlanData& plan, const std::string& path, std::string* err = nullptr);
bool loadPlan(PlanData& plan, const std::string& path, std::string* err = nullptr);

}
