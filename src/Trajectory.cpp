#include "Trajectory.h"

#include "GeoMath.h"

#include <algorithm>
#include <cmath>

namespace furberus {

std::vector<glm::vec3> integrateTrajectory(double launchLatRad, double launchLonRad,
                                           double targetLatRad, double targetLonRad,
                                           double flightTimeSec) {
    // Great-circle path from L to T with a sine altitude bump. Apex altitude
    // matches the apex of an equivalent ballistic with tFlight: h = g*t^2/8.
    glm::dvec3 L = glm::normalize(latLonToEcef(launchLatRad, launchLonRad, 1.0));
    glm::dvec3 T = glm::normalize(latLonToEcef(targetLatRad, targetLonRad, 1.0));
    double cosO = std::clamp(glm::dot(L, T), -1.0, 1.0);
    double omega = std::acos(cosO);
    double so = std::sin(omega);

    double tFlight = std::max(30.0, flightTimeSec);
    double apexAltN = (0.125 * G * tFlight * tFlight) / EARTH_RADIUS_M;
    apexAltN = std::min(apexAltN, 0.5);  // cap at half a radius for sane visuals

    const int steps = 128;
    std::vector<glm::vec3> out;
    out.reserve(steps + 1);
    for (int k = 0; k <= steps; ++k) {
        double t = static_cast<double>(k) / steps;
        glm::dvec3 dir;
        if (so < 1e-6) {
            dir = L;
        } else {
            dir = (std::sin((1.0 - t) * omega) / so) * L +
                  (std::sin(t * omega) / so) * T;
        }
        double altBump = apexAltN * std::sin(PI * t);
        out.push_back(glm::vec3((1.0 + altBump) * dir));
    }
    return out;
}

}
