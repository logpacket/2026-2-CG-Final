#include "engine/interaction/CameraController.h"

namespace {

constexpr float kOrbitRadiansPerPixel = 0.005f;
constexpr float kPanSpeedPerDistance = 0.5f;

}  // namespace

void CameraController::update(const InputState& input, const glm::vec2& panAxes, float deltaSeconds)
{
    orbit_.pan(panAxes, kPanSpeedPerDistance * orbit_.distanceMeters() * deltaSeconds);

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
