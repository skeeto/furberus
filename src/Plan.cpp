#include "Plan.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

namespace furberus {

using nlohmann::json;

static void to_json(json& j, const LatLon& v) {
    j = json{{"lat", v.lat}, {"lon", v.lon}};
}
static void from_json(const json& j, LatLon& v) {
    v.lat = j.value("lat", 0.0);
    v.lon = j.value("lon", 0.0);
}

static void to_json(json& j, const Polygon& p) {
    j = json{
        {"id", p.id}, {"name", p.name}, {"color", p.color}, {"vertices", p.vertices}};
}
static void from_json(const json& j, Polygon& p) {
    p.id = j.value("id", "");
    p.name = j.value("name", "");
    if (j.contains("color")) p.color = j["color"].get<std::array<float, 4>>();
    if (j.contains("vertices")) p.vertices = j["vertices"].get<std::vector<LatLon>>();
}

static void to_json(json& j, const Treat& t) {
    j = json{
        {"id", t.id}, {"name", t.name},
        {"launch", {{"from_la_id", t.fromLaId}, {"lat", t.launch.lat}, {"lon", t.launch.lon}}},
        {"target", {{"to_da_id", t.toDaId}, {"lat", t.target.lat}, {"lon", t.target.lon}}},
        {"flight_time_s", t.flightTimeSec}, {"color", t.color}};
}
static void from_json(const json& j, Treat& t) {
    t.id = j.value("id", "");
    t.name = j.value("name", "");
    if (j.contains("launch")) {
        t.fromLaId = j["launch"].value("from_la_id", "");
        t.launch.lat = j["launch"].value("lat", 0.0);
        t.launch.lon = j["launch"].value("lon", 0.0);
    }
    if (j.contains("target")) {
        t.toDaId = j["target"].value("to_da_id", "");
        t.target.lat = j["target"].value("lat", 0.0);
        t.target.lon = j["target"].value("lon", 0.0);
    }
    t.flightTimeSec = j.value("flight_time_s", 600.0);
    if (j.contains("color")) t.color = j["color"].get<std::array<float, 4>>();
}

static void to_json(json& j, const PointUnit& u) {
    j = json{{"id", u.id}, {"name", u.name}, {"lat", u.lat}, {"lon", u.lon}};
}
static void from_json(const json& j, PointUnit& u) {
    u.id = j.value("id", "");
    u.name = j.value("name", "");
    u.lat = j.value("lat", 0.0);
    u.lon = j.value("lon", 0.0);
}

std::string nextId(const std::string& prefix, int n) {
    std::ostringstream os;
    os << prefix << "-" << n;
    return os.str();
}

LatLon randomPointInPolygon(const Polygon& p, std::mt19937& rng) {
    if (p.vertices.empty()) return {};
    if (p.vertices.size() == 1) return p.vertices[0];
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    std::vector<double> weights;
    weights.reserve(p.vertices.size());
    double sum = 0.0;
    for (size_t i = 0; i < p.vertices.size(); ++i) {
        double w = dist(rng);
        weights.push_back(w);
        sum += w;
    }
    LatLon out{0.0, 0.0};
    for (size_t i = 0; i < p.vertices.size(); ++i) {
        double f = weights[i] / sum;
        out.lat += p.vertices[i].lat * f;
        out.lon += p.vertices[i].lon * f;
    }
    return out;
}

bool savePlan(const PlanData& plan, const std::string& path, std::string* err) {
    try {
        json j = {
            {"version", plan.version},
            {"name", plan.name},
            {"lunch_areas", plan.lunchAreas},
            {"dining_areas", plan.diningAreas},
            {"treats", plan.treats},
            {"beagis_ships", plan.beagisShips},
            {"yippy_too_stations", plan.yippyTooStations}};
        std::ofstream out(path);
        if (!out) {
            if (err) *err = "Could not open " + path + " for write";
            return false;
        }
        out << j.dump(2);
        return true;
    } catch (const std::exception& e) {
        if (err) *err = e.what();
        return false;
    }
}

bool loadPlan(PlanData& plan, const std::string& path, std::string* err) {
    try {
        std::ifstream in(path);
        if (!in) {
            if (err) *err = "Could not open " + path + " for read";
            return false;
        }
        json j;
        in >> j;
        plan.version = j.value("version", 1);
        plan.name = j.value("name", "Untitled Plan");
        plan.lunchAreas = j.value("lunch_areas", std::vector<Polygon>{});
        plan.diningAreas = j.value("dining_areas", std::vector<Polygon>{});
        plan.treats = j.value("treats", std::vector<Treat>{});
        plan.beagisShips = j.value("beagis_ships", std::vector<PointUnit>{});
        plan.yippyTooStations = j.value("yippy_too_stations", std::vector<PointUnit>{});
        return true;
    } catch (const std::exception& e) {
        if (err) *err = e.what();
        return false;
    }
}

}
