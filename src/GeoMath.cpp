#include "GeoMath.h"

#include <algorithm>
#include <cmath>

namespace furberus {

glm::dvec3 latLonToEcef(double latRad, double lonRad, double r) {
    return r * glm::dvec3(std::cos(latRad) * std::sin(lonRad),
                          std::sin(latRad),
                          std::cos(latRad) * std::cos(lonRad));
}

std::pair<double, double> ecefToLatLon(glm::dvec3 p) {
    p = glm::normalize(p);
    double lat = std::asin(std::clamp(p.y, -1.0, 1.0));
    double lon = std::atan2(p.x, p.z);
    return {lat, lon};
}

std::vector<glm::vec3> greatCircleArc(glm::dvec3 a, glm::dvec3 b, int steps, double radius) {
    a = glm::normalize(a);
    b = glm::normalize(b);
    double cosO = std::clamp(glm::dot(a, b), -1.0, 1.0);
    double omega = std::acos(cosO);
    double so = std::sin(omega);

    std::vector<glm::vec3> out;
    out.reserve(steps + 1);
    for (int k = 0; k <= steps; ++k) {
        double t = static_cast<double>(k) / steps;
        glm::dvec3 p;
        if (so < 1e-6) {
            p = a;
        } else {
            p = (std::sin((1.0 - t) * omega) / so) * a + (std::sin(t * omega) / so) * b;
        }
        out.push_back(glm::vec3(p * radius));
    }
    return out;
}

}
