#include "Camera.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace furberus {

glm::vec3 Camera::eye() const {
    return distance * glm::vec3(std::cos(pitch) * std::sin(yaw),
                                std::sin(pitch),
                                std::cos(pitch) * std::cos(yaw));
}

glm::mat4 Camera::view() const {
    return glm::lookAt(eye(), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::proj(float aspect) const {
    return glm::perspective(glm::radians(fovDeg), aspect, nearPlane, farPlane);
}

void Camera::drag(float dxPx, float dyPx) {
    constexpr float k = 0.005f;
    yaw -= dxPx * k;
    pitch += dyPx * k;
    clamp();
}

void Camera::zoom(float scrollY) {
    distance *= std::pow(0.9f, scrollY);
    clamp();
}

void Camera::clamp() {
    constexpr float lim = 1.5707f;
    pitch = std::clamp(pitch, -lim, lim);
    distance = std::clamp(distance, 1.05f, 20.0f);
}

}
