#include "engine/interaction/CameraController.h"

#include "core/geometry/Primitives.h"
#include "TestFramework.h"

#include <cmath>

namespace {

constexpr double kEpsilon = 1e-4;

InputState rightDrag(const ButtonState& previous, bool isDown, float dx)
{
    InputState input;
    input.rightButton = nextButtonState(previous, isDown);
    input.cursorDeltaWindow = glm::vec2(dx, 0.0f);
    return input;
}

}  // namespace

TEST_CASE(rightDragStartedInSceneTurnsUntilReleased)
{
    CameraController controller;
    const float startYaw = controller.firstPerson().yawRadians();

    const InputState press = rightDrag(ButtonState{}, true, 10.0f);
    controller.update(press, glm::vec2(0.0f), 0.0f, false, 0.0f, {});
    const float afterPress = controller.firstPerson().yawRadians();
    CHECK(std::abs(afterPress - startYaw) > kEpsilon);

    const InputState hold = rightDrag(press.rightButton, true, 10.0f);
    controller.update(hold, glm::vec2(0.0f), 0.0f, false, 0.0f, {});
    const float afterHold = controller.firstPerson().yawRadians();
    CHECK(std::abs(afterHold - afterPress) > kEpsilon);

    controller.update(rightDrag(hold.rightButton, false, 10.0f), glm::vec2(0.0f), 0.0f, false, 0.0f, {});
    CHECK_NEAR(controller.firstPerson().yawRadians(), afterHold, kEpsilon);
}

TEST_CASE(rightDragStartedOverUiDoesNotTurn)
{
    CameraController controller;
    const float startYaw = controller.firstPerson().yawRadians();
    const InputState press = withoutNewMouseInput(rightDrag(ButtonState{}, true, 10.0f));
    controller.update(press, glm::vec2(0.0f), 0.0f, false, 0.0f, {});
    controller.update(rightDrag(press.rightButton, true, 10.0f), glm::vec2(0.0f), 0.0f, false, 0.0f, {});
    CHECK_NEAR(controller.firstPerson().yawRadians(), startYaw, kEpsilon);
}

TEST_CASE(runningWalksThreeTimesFarther)
{
    CameraController walking;
    CameraController running;
    const glm::vec3 start = walking.firstPerson().position();
    walking.update(InputState{}, glm::vec2(0.0f, 1.0f), 0.0f, false, 1.0f, {});
    running.update(InputState{}, glm::vec2(0.0f, 1.0f), 0.0f, true, 1.0f, {});

    const float walked = glm::length(walking.firstPerson().position() - start);
    const float ran = glm::length(running.firstPerson().position() - start);
    CHECK_NEAR(walked, 12.0, kEpsilon);
    CHECK_NEAR(ran, 36.0, kEpsilon);
}

TEST_CASE(fastRunDoesNotSkipThroughThinObstacle)
{
    // 처음 위치 바로 앞(-Z)에 얇은 기둥을 두고 1 초 동안 달린다 (12 m, 기둥보다 훨씬 멀리)
    CameraController controller;
    const glm::vec3 start = controller.firstPerson().position();
    CircleColliders colliders;
    colliders.obstacles = {{glm::vec2(start.x, start.z - 3.0f), 0.1f}};
    controller.setColliders(colliders);

    controller.update(InputState{}, glm::vec2(0.0f, 1.0f), 0.0f, true, 1.0f, {});
    CHECK(controller.firstPerson().position().z > start.z - 3.0f);
}

TEST_CASE(runningIntoThinWallDoesNotPassThrough)
{
    CameraController controller;
    const glm::vec3 start = controller.firstPerson().position();
    const Bvh wallShape(makeBox(glm::vec3(20.0f, 20.0f, 0.02f)));
    SceneObject wall;
    wall.bvh = &wallShape;
    wall.localBounds = wallShape.bounds();
    wall.transform.position = glm::vec3(start.x, start.y, start.z - 3.0f);

    controller.update(InputState{}, glm::vec2(0.0f, 1.0f), 0.0f, true, 1.0f, {&wall});
    CHECK_NEAR(controller.firstPerson().position().z, start.z - 3.0f + 0.01f + controller.body().radiusMeters,
               0.01);
}

TEST_CASE(climbAxisRaisesAndLowersEyeWithoutMovingSideways)
{
    CameraController controller;
    const glm::vec3 start = controller.firstPerson().position();

    controller.update(InputState{}, glm::vec2(0.0f), 1.0f, false, 0.5f, {});
    const glm::vec3 raised = controller.firstPerson().position();
    CHECK_NEAR(raised.y, start.y + 3.0f, kEpsilon);
    CHECK_NEAR(raised.x, start.x, kEpsilon);
    CHECK_NEAR(raised.z, start.z, kEpsilon);

    controller.update(InputState{}, glm::vec2(0.0f), -1.0f, false, 0.5f, {});
    CHECK_VEC3_NEAR(controller.firstPerson().position(), start, kEpsilon);
}

TEST_CASE(runningClimbsThreeTimesFaster)
{
    CameraController climbing;
    CameraController running;
    const float startY = climbing.firstPerson().position().y;
    climbing.update(InputState{}, glm::vec2(0.0f), 1.0f, false, 1.0f, {});
    running.update(InputState{}, glm::vec2(0.0f), 1.0f, true, 1.0f, {});
    CHECK_NEAR(climbing.firstPerson().position().y - startY, 6.0, kEpsilon);
    CHECK_NEAR(running.firstPerson().position().y - startY, 18.0, kEpsilon);
}

TEST_CASE(eyeStopsAboveFloorAndBelowCeiling)
{
    CameraController controller;
    controller.setCeiling(40.0f);

    controller.update(InputState{}, glm::vec2(0.0f), -1.0f, true, 10.0f, {});
    CHECK_NEAR(controller.firstPerson().position().y, kLowestEyeMeters, kEpsilon);

    controller.update(InputState{}, glm::vec2(0.0f), 1.0f, true, 10.0f, {});
    CHECK_NEAR(controller.firstPerson().position().y, 40.0f - kCeilingHeadroomMeters, kEpsilon);
}

TEST_CASE(climbingKeepsWallCollision)
{
    CameraController controller;
    const glm::vec3 start = controller.firstPerson().position();
    CircleColliders colliders;
    colliders.obstacles = {{glm::vec2(start.x, start.z - 3.0f), 1.0f}};
    controller.setColliders(colliders);

    controller.update(InputState{}, glm::vec2(0.0f, 1.0f), 1.0f, true, 1.0f, {});
    CHECK(controller.firstPerson().position().z > start.z - 3.0f);
    CHECK(controller.firstPerson().position().y > start.y);
}

TEST_CASE(ceilingBelowLowestEyeKeepsEyeAtLowest)
{
    CameraController controller;
    controller.setCeiling(3.0f);
    controller.update(InputState{}, glm::vec2(0.0f), 1.0f, false, 1.0f, {});
    CHECK_NEAR(controller.firstPerson().position().y, kLowestEyeMeters, kEpsilon);
}
