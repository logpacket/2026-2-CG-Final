// 한 점(target)을 중심으로 도는 카메라 조작. 회전·확대·이동 입력을 받아 Camera 의 위치를 정한다.
#pragma once

#include "engine/scene/Camera.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

// 주의: 위아래 각도와 거리는 범위 안으로 제한한다. 카메라가 바닥 아래로 내려가거나 target 을 지나치지 않게 한다.
class OrbitCamera {
public:
    OrbitCamera() = default;
    // yaw 가 0 이면 +Z 쪽에서 target 을 바라본다. pitch 는 바닥에서 올려다본 각도다.
    OrbitCamera(const glm::vec3& target, float yawRadians, float pitchRadians, float distanceMeters);

    void orbit(float deltaYawRadians, float deltaPitchRadians);
    // steps 가 + 면 가까워진다 (휠을 위로 굴릴 때).
    void zoom(float steps);
    // 바닥과 평행하게 target 을 옮긴다. axes.x 는 화면 오른쪽, axes.y 는 화면 안쪽 방향이다.
    void pan(const glm::vec2& axes, float meters);

    // camera 의 위치와 target 을 지금 상태로 맞춘다. 화각과 near/far 는 그대로 둔다.
    void apply(Camera& camera) const;

    glm::vec3 position() const;
    const glm::vec3& target() const { return target_; }
    float yawRadians() const { return yawRadians_; }
    float pitchRadians() const { return pitchRadians_; }
    float distanceMeters() const { return distanceMeters_; }

private:
    glm::vec3 target_{0.0f, 1.0f, 0.0f};
    float yawRadians_ = 0.0f;
    float pitchRadians_ = 0.4f;
    float distanceMeters_ = 16.0f;
};
