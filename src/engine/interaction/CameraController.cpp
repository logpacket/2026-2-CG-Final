#include "engine/interaction/CameraController.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cmath>

namespace {

constexpr glm::vec3 kInitialEyePosition{0.0f, 7.5f, 58.0f};
constexpr float kInitialEyeYawRadians = 0.0f;
constexpr float kInitialEyePitchRadians = -0.12f;
constexpr float kLookRadiansPerPixel = 0.003f;
constexpr float kWalkMetersPerSecond = 12.0f;  // 전시관이 넓어서(지름 약 140 m) 빠르게 걷는다
constexpr float kRunMultiplier = 3.0f;

}  // namespace

CameraController::CameraController()
    : firstPerson_(kInitialEyePosition, kInitialEyeYawRadians, kInitialEyePitchRadians)
{}

void CameraController::update(const InputState& input, const glm::vec2& moveAxes, bool isRunning,
                              float deltaSeconds, const std::vector<const SceneObject*>& obstacles)
{
    // 한 번에 몸 반지름보다 많이 움직이면 얇은 곳을 건너뛸 수 있으므로 나눠서 움직이며 밀어낸다
    const float meters = kWalkMetersPerSecond * (isRunning ? kRunMultiplier : 1.0f) * deltaSeconds;
    const int steps = std::max(1, static_cast<int>(std::ceil(meters / body_.radiusMeters)));
    for (int step = 0; step < steps; ++step) {
        const glm::vec3 from = firstPerson_.position();
        const glm::vec3 moved =
            moveCameraBody(from, from + firstPerson_.walkOffset(moveAxes, meters / static_cast<float>(steps)),
                           body_, obstacles);
        const glm::vec2 resolved = pushOut(glm::vec2(moved.x, moved.z), body_.radiusMeters, colliders_);
        firstPerson_.setPosition(glm::vec3(resolved.x, moved.y, resolved.y));
    }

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
