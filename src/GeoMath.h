#pragma once

#include <glm/glm.hpp>
#include <utility>
#include <vector>

namespace furberus {

constexpr double EARTH_RADIUS_M = 6371000.0;
constexpr double G = 9.80665;
constexpr double PI = 3.14159265358979323846;

inline double deg2rad(double d) { return d * (PI / 180.0); }
inline double rad2deg(double r) { return r * (180.0 / PI); }

glm::dvec3 latLonToEcef(double latRad, double lonRad, double r);
std::pair<double, double> ecefToLatLon(glm::dvec3 p);

std::vector<glm::vec3> greatCircleArc(glm::dvec3 a, glm::dvec3 b, int steps, double radius);

}
