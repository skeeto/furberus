#pragma once

#include <glm/glm.hpp>
#include <vector>

namespace furberus {

// Integrate a "treat" ballistic trajectory in ECEF (real meters), return polyline
// in normalized (Earth-radii) units suitable for upload.
std::vector<glm::vec3> integrateTrajectory(double launchLatRad, double launchLonRad,
                                           double targetLatRad, double targetLonRad,
                                           double flightTimeSec);

}
