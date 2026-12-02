// 한 점(target)을 중심으로 도는 카메라 조작. 회전·확대·이동 입력을 받아 Camera 의 위치를 정한다.
#pragma once

#include "engine/scene/Camera.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

class OrbitCamera {
public:
    OrbitCamera() = default;
    OrbitCamera(const glm::vec3& target, float yawRadians, float pitchRadians, float distanceMeters);

    void orbit(float deltaYawRadians, float deltaPitchRadians);
    void zoom(float steps);
    void pan(const glm::vec2& axes, float meters);

    Camera camera() const;

    glm::vec3 position() const;
    const glm::vec3& target() const { return target_; }
    float yawRadians() const { return yawRadians_; }
    float pitchRadians() const { return pitchRadians_; }
    float distanceMeters() const { return distanceMeters_; }

private:
    glm::vec3 target_{0.0f, 1.0f, 0.0f};
    float yawRadians_ = 0.0f;
    float pitchRadians_ = 0.38f;
    float distanceMeters_ = 16.0f;
};
