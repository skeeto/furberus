#pragma once

#include <glm/glm.hpp>

namespace furberus {

class Camera {
public:
    float yaw = 0.6f;
    float pitch = 0.3f;
    float distance = 3.0f;

    float fovDeg = 50.0f;
    float nearPlane = 0.001f;
    float farPlane = 100.0f;

    glm::vec3 eye() const;
    glm::mat4 view() const;
    glm::mat4 proj(float aspect) const;

    void drag(float dxPx, float dyPx);
    void zoom(float scrollY);
    void clamp();
};

}
