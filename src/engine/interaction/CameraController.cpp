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
constexpr float kClimbMetersPerSecond = 6.0f;
constexpr float kBodyRadiusMeters = 0.5f;  // 카메라를 이 반지름의 세로 기둥(서 있는 사람)으로 보고 부딪힌다

}  // namespace

CameraController::CameraController()
    : firstPerson_(kInitialEyePosition, kInitialEyeYawRadians, kInitialEyePitchRadians)
{}

void CameraController::update(const InputState& input, const glm::vec2& moveAxes, float climbAxis,
                              bool isRunning, float deltaSeconds)
{
    const float speedMultiplier = isRunning ? kRunMultiplier : 1.0f;
    firstPerson_.climb(std::clamp(climbAxis, -1.0f, 1.0f) * kClimbMetersPerSecond * speedMultiplier *
                       deltaSeconds);
    const glm::vec3 eye = firstPerson_.position();
    const float highest = std::max(kLowestEyeMeters, ceilingMeters_ - kCeilingHeadroomMeters);
    firstPerson_.setPosition(glm::vec3(eye.x, std::clamp(eye.y, kLowestEyeMeters, highest), eye.z));

    // 한 번에 몸 반지름보다 많이 움직이면 얇은 곳을 건너뛸 수 있으므로 나눠서 움직이며 밀어낸다
    const float meters = kWalkMetersPerSecond * speedMultiplier * deltaSeconds;
    const int steps = std::max(1, static_cast<int>(std::ceil(meters / kBodyRadiusMeters)));
    for (int step = 0; step < steps; ++step) {
        firstPerson_.move(moveAxes, meters / static_cast<float>(steps));
        const glm::vec3 position = firstPerson_.position();
        const glm::vec2 resolved = pushOut(glm::vec2(position.x, position.z), kBodyRadiusMeters, colliders_);
        firstPerson_.setPosition(glm::vec3(resolved.x, position.y, resolved.y));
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
