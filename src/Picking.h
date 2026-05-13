#pragma once

#include <glm/glm.hpp>
#include <optional>

namespace furberus {

struct Ray {
    glm::vec3 origin;
    glm::vec3 dir;
};

Ray screenToWorldRay(float mxPx, float myPx, int vpWidthPx, int vpHeightPx,
                     const glm::mat4& view, const glm::mat4& proj);

std::optional<glm::vec3> intersectRayUnitSphere(const Ray& r);

}
