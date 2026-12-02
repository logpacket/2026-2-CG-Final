#include "engine/interaction/CameraController.h"

namespace {

constexpr float kOrbitRadiansPerPixel = 0.005f;
constexpr float kPanSpeedPerDistance = 0.5f;  // 1초에 카메라 거리의 절반만큼 움직인다. 멀리서 볼수록 빠르다

}  // namespace

void CameraController::update(const InputState& input, const glm::vec2& panAxes, float deltaSeconds)
{
    orbit_.pan(panAxes, kPanSpeedPerDistance * orbit_.distanceMeters() * deltaSeconds);

    // 드래그는 시작한 곳으로 판단한다. 장면에서 시작했으면 커서가 UI 위로 지나가도 이어진다.
    if (input.rightButton.pressed) {
        isOrbiting_ = true;
    }
    if (!input.rightButton.down) {
        isOrbiting_ = false;
    }
    if (isOrbiting_) {
        orbit_.orbit(-input.cursorDeltaWindow.x * kOrbitRadiansPerPixel,
                     input.cursorDeltaWindow.y * kOrbitRadiansPerPixel);
    }
    orbit_.zoom(input.scrollSteps);
}
