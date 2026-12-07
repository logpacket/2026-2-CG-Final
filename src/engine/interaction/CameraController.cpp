#include "engine/interaction/CameraController.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <algorithm>

namespace {

constexpr glm::vec3 kInitialEyePosition{0.0f, 7.5f, 58.0f};
constexpr float kInitialEyeYawRadians = 0.0f;
constexpr float kInitialEyePitchRadians = -0.12f;
constexpr float kLookRadiansPerPixel = 0.003f;
constexpr float kWalkMetersPerSecond = 12.0f;  // 전시관이 넓어서(지름 약 140 m) 빠르게 걷는다
constexpr float kRunMultiplier = 3.0f;
constexpr float kClimbMetersPerSecond = 6.0f;

}  // namespace

CameraController::CameraController()
    : firstPerson_(kInitialEyePosition, kInitialEyeYawRadians, kInitialEyePitchRadians)
{}

void CameraController::update(const InputState& input, const glm::vec2& moveAxes, float climbAxis,
                              bool isRunning, float deltaSeconds,
                              const std::vector<const SceneObject*>& obstacles)
{
    const float speedMultiplier = isRunning ? kRunMultiplier : 1.0f;
    firstPerson_.climb(std::clamp(climbAxis, -1.0f, 1.0f) * kClimbMetersPerSecond * speedMultiplier *
                       deltaSeconds);
    const glm::vec3 eye = firstPerson_.position();
    const float highest = std::max(kLowestEyeMeters, ceilingMeters_ - kCeilingHeadroomMeters);
    firstPerson_.setPosition(glm::vec3(eye.x, std::clamp(eye.y, kLowestEyeMeters, highest), eye.z));

    const float meters = kWalkMetersPerSecond * speedMultiplier * deltaSeconds;
    const glm::vec3 from = firstPerson_.position();
    firstPerson_.setPosition(collisionEnabled_
                                 ? moveCameraBody(from, from + firstPerson_.walkOffset(moveAxes, meters),
                                                  body_, obstacles, colliders_)
                                 : from + firstPerson_.walkOffset(moveAxes, meters));

    if (input.rightButton.pressed) {
        isTurning_ = true;
    }
    if (!input.rightButton.down) {
        isTurning_ = false;
    }
    if (isTurning_) {
        firstPerson_.look(-input.cursorDeltaWindow.x * kLookRadiansPerPixel,
                          -input.cursorDeltaWindow.y * kLookRadiansPerPixel);
    }
}
