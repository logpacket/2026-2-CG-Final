#include "engine/scene/FirstPersonCamera.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <cmath>

namespace {

constexpr float kMaxPitchRadians = 1.5533430f;  // 89°

// yaw·pitch 방향의 단위 벡터. yaw 0, pitch 0 이면 -Z.
glm::vec3 directionOf(float yawRadians, float pitchRadians)
{
    const float horizontal = std::cos(pitchRadians);
    return {-std::sin(yawRadians) * horizontal, std::sin(pitchRadians), -std::cos(yawRadians) * horizontal};
}

}  // namespace

FirstPersonCamera::FirstPersonCamera(const glm::vec3& position, float yawRadians, float pitchRadians)
    : position_(position), yawRadians_(yawRadians),
      pitchRadians_(glm::clamp(pitchRadians, -kMaxPitchRadians, kMaxPitchRadians))
{}

void FirstPersonCamera::look(float deltaYawRadians, float deltaPitchRadians)
{
    yawRadians_ += deltaYawRadians;
    pitchRadians_ = glm::clamp(pitchRadians_ + deltaPitchRadians, -kMaxPitchRadians, kMaxPitchRadians);
}

void FirstPersonCamera::move(const glm::vec2& axes, float meters)
{
    position_ += walkOffset(axes, meters);
}

glm::vec3 FirstPersonCamera::walkOffset(const glm::vec2& axes, float meters) const
{
    glm::vec2 direction = axes;
    const float length = glm::length(direction);
    if (length > 1.0f) {
        direction /= length;
    }
    const glm::vec3 right(std::cos(yawRadians_), 0.0f, -std::sin(yawRadians_));
    const glm::vec3 flatForward(-std::sin(yawRadians_), 0.0f, -std::cos(yawRadians_));
    return (right * direction.x + flatForward * direction.y) * meters;
}

Camera FirstPersonCamera::camera() const
{
    Camera camera;
    camera.position = position_;
    camera.target = position_ + forward();
    return camera;
}

glm::vec3 FirstPersonCamera::forward() const
{
    return directionOf(yawRadians_, pitchRadians_);
}
