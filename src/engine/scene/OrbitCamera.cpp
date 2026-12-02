#include "engine/scene/OrbitCamera.h"

#include <glm/common.hpp>

#include <cmath>

namespace {

constexpr float kMinPitchRadians = 0.05f;  // 약 3도. 0 이면 바닥과 같은 높이라 바닥이 선으로 보인다
constexpr float kMaxPitchRadians = 1.45f;  // 약 83도. 90도가 되면 위 방향을 정할 수 없다
constexpr float kMinDistanceMeters = 2.0f;
constexpr float kMaxDistanceMeters = 60.0f;
constexpr float kZoomFactorPerStep = 0.9f;  // 휠 한 칸에 거리를 10% 줄인다

}  // namespace

OrbitCamera::OrbitCamera(const glm::vec3& target, float yawRadians, float pitchRadians, float distanceMeters)
    : target_(target), yawRadians_(yawRadians),
      pitchRadians_(glm::clamp(pitchRadians, kMinPitchRadians, kMaxPitchRadians)),
      distanceMeters_(glm::clamp(distanceMeters, kMinDistanceMeters, kMaxDistanceMeters))
{}

void OrbitCamera::orbit(float deltaYawRadians, float deltaPitchRadians)
{
    yawRadians_ += deltaYawRadians;
    pitchRadians_ = glm::clamp(pitchRadians_ + deltaPitchRadians, kMinPitchRadians, kMaxPitchRadians);
}

void OrbitCamera::zoom(float steps)
{
    const float scaled = distanceMeters_ * std::pow(kZoomFactorPerStep, steps);
    distanceMeters_ = glm::clamp(scaled, kMinDistanceMeters, kMaxDistanceMeters);
}

void OrbitCamera::pan(const glm::vec2& axes, float meters)
{
    // 바닥에 투영한 카메라의 오른쪽과 앞쪽 방향
    const glm::vec3 right(std::cos(yawRadians_), 0.0f, -std::sin(yawRadians_));
    const glm::vec3 forward(-std::sin(yawRadians_), 0.0f, -std::cos(yawRadians_));
    target_ += (right * axes.x + forward * axes.y) * meters;
}

Camera OrbitCamera::camera() const
{
    Camera camera;
    camera.position = position();
    camera.target = target_;
    return camera;
}

glm::vec3 OrbitCamera::position() const
{
    const float horizontal = std::cos(pitchRadians_) * distanceMeters_;
    const glm::vec3 offset(horizontal * std::sin(yawRadians_), std::sin(pitchRadians_) * distanceMeters_,
                           horizontal * std::cos(yawRadians_));
    return target_ + offset;
}
