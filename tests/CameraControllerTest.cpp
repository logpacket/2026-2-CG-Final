#include "engine/interaction/CameraController.h"

#include "TestFramework.h"

#include <cmath>

namespace {

constexpr double kEpsilon = 1e-4;

// 오른쪽 버튼을 지난 프레임 상태에서 isDown 으로 바꾸고 커서를 dx 만큼 옮긴 입력
InputState rightDrag(const ButtonState& previous, bool isDown, float dx)
{
    InputState input;
    input.rightButton = nextButtonState(previous, isDown);
    input.cursorDeltaWindow = glm::vec2(dx, 0.0f);
    return input;
}

}  // namespace

TEST_CASE(rightDragStartedInSceneOrbitsUntilReleased)
{
    CameraController controller;
    const float startYaw = controller.orbit().yawRadians();

    const InputState press = rightDrag(ButtonState{}, true, 10.0f);
    controller.update(press, glm::vec2(0.0f), 0.0f);
    const float afterPress = controller.orbit().yawRadians();
    CHECK(std::abs(afterPress - startYaw) > kEpsilon);

    const InputState hold = rightDrag(press.rightButton, true, 10.0f);
    controller.update(hold, glm::vec2(0.0f), 0.0f);
    const float afterHold = controller.orbit().yawRadians();
    CHECK(std::abs(afterHold - afterPress) > kEpsilon);

    controller.update(rightDrag(hold.rightButton, false, 10.0f), glm::vec2(0.0f), 0.0f);
    CHECK_NEAR(controller.orbit().yawRadians(), afterHold, kEpsilon);
}

TEST_CASE(rightDragStartedOverUiDoesNotOrbit)
{
    CameraController controller;
    const float startYaw = controller.orbit().yawRadians();
    // UI 위에서 누른 버튼은 withoutNewMouseInput 이 pressed 를 지운다.
    const InputState press = withoutNewMouseInput(rightDrag(ButtonState{}, true, 10.0f));
    controller.update(press, glm::vec2(0.0f), 0.0f);
    controller.update(rightDrag(press.rightButton, true, 10.0f), glm::vec2(0.0f), 0.0f);
    CHECK_NEAR(controller.orbit().yawRadians(), startYaw, kEpsilon);
}

TEST_CASE(panSpeedGrowsWithCameraDistance)
{
    CameraController controller;
    const glm::vec3 start = controller.orbit().target();
    const float distance = controller.orbit().distanceMeters();
    controller.update(InputState{}, glm::vec2(1.0f, 0.0f), 1.0f);
    // yaw 가 0 이면 화면 오른쪽은 +X 다. 1초에 거리의 절반만큼 움직인다.
    CHECK_VEC3_NEAR(controller.orbit().target(), start + glm::vec3(0.5f * distance, 0.0f, 0.0f), kEpsilon);
}
