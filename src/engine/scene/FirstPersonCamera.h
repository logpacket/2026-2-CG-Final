// 1인칭(FPS) 카메라 조작. 카메라 위치에서 고개를 돌리고(yaw·pitch), 바닥과 평행하게 걸어 다니고, 위아래로 오르내린다.
#pragma once

#include "engine/scene/Camera.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

// yaw 0 이면 -Z 쪽을 보고, yaw 가 커지면 위에서 볼 때 반시계(왼쪽)로 돈다.
// pitch 는 수평 0, 위를 보면 +, 아래를 보면 - 이다.
class FirstPersonCamera {
public:
    FirstPersonCamera() = default;
    FirstPersonCamera(const glm::vec3& position, float yawRadians, float pitchRadians);

    // 고개 돌리기. pitch 는 위아래 약 89° 에서 막아 화면이 뒤집히지 않게 한다.
    void look(float deltaYawRadians, float deltaPitchRadians);
    // axes.x: 오른쪽(+) / 왼쪽(-), axes.y: 앞(+) / 뒤(-). 위아래를 보고 있어도 바닥과 평행하게 meters 만큼 움직인다.
    // 대각선(두 키를 함께)이라고 더 빨라지지 않는다.
    void move(const glm::vec2& axes, float meters);
    glm::vec3 walkOffset(const glm::vec2& axes, float meters) const;
    void climb(float meters) { position_.y += meters; }

    Camera camera() const;

    void setPosition(const glm::vec3& position) { position_ = position; }

    glm::vec3 forward() const;  // 바라보는 방향 (단위 벡터)
    const glm::vec3& position() const { return position_; }
    float yawRadians() const { return yawRadians_; }
    float pitchRadians() const { return pitchRadians_; }

private:
    glm::vec3 position_{0.0f, 1.7f, 0.0f};
    float yawRadians_ = 0.0f;
    float pitchRadians_ = 0.0f;
};
