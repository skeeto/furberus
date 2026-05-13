#include "Picking.h"

#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>

namespace furberus {

Ray screenToWorldRay(float mxPx, float myPx, int vpWidthPx, int vpHeightPx,
                     const glm::mat4& view, const glm::mat4& proj) {
    float xNdc = 2.0f * (mxPx + 0.5f) / vpWidthPx - 1.0f;
    float yNdc = 1.0f - 2.0f * (myPx + 0.5f) / vpHeightPx;

    glm::mat4 invVP = glm::inverse(proj * view);
    glm::vec4 p0 = invVP * glm::vec4(xNdc, yNdc, -1.0f, 1.0f);
    glm::vec4 p1 = invVP * glm::vec4(xNdc, yNdc, 1.0f, 1.0f);
    p0 /= p0.w;
    p1 /= p1.w;

    Ray r;
    r.origin = glm::vec3(p0);
    r.dir = glm::normalize(glm::vec3(p1 - p0));
    return r;
}

std::optional<glm::vec3> intersectRayUnitSphere(const Ray& r) {
    glm::vec3 oc = r.origin;
    float b = glm::dot(oc, r.dir);
    float c = glm::dot(oc, oc) - 1.0f;
    float disc = b * b - c;
    if (disc < 0.0f) return std::nullopt;
    float s = std::sqrt(disc);
    float t = -b - s;
    if (t < 0.0f) t = -b + s;
    if (t < 0.0f) return std::nullopt;
    return r.origin + t * r.dir;
}

}
