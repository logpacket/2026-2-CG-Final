#include "engine/scene/FirstPersonCamera.h"

#include "TestFramework.h"

#include <cmath>

namespace {

constexpr double kEpsilon = 1e-4;
constexpr float kQuarterTurnRadians = 1.5707963f;

}  // namespace

TEST_CASE(firstPersonCameraWithZeroYawLooksAlongMinusZ)
{
    const FirstPersonCamera camera(glm::vec3(1.0f, 2.0f, 3.0f), 0.0f, 0.0f);
    CHECK_VEC3_NEAR(camera.forward(), glm::vec3(0.0f, 0.0f, -1.0f), kEpsilon);

    const Camera view = camera.camera();
    CHECK_VEC3_NEAR(view.position, glm::vec3(1.0f, 2.0f, 3.0f), kEpsilon);
    CHECK_VEC3_NEAR(view.target, glm::vec3(1.0f, 2.0f, 2.0f), kEpsilon);
}

TEST_CASE(lookTurnsLeftWithPositiveYawAndStopsBeforeStraightUpOrDown)
{
    FirstPersonCamera camera(glm::vec3(0.0f), 0.0f, 0.0f);
    camera.look(kQuarterTurnRadians, 0.0f);
    CHECK_VEC3_NEAR(camera.forward(), glm::vec3(-1.0f, 0.0f, 0.0f), kEpsilon);

    camera.look(0.0f, 10.0f);
    CHECK(camera.pitchRadians() < kQuarterTurnRadians);
    CHECK(camera.forward().y > 0.99f);

    camera.look(0.0f, -20.0f);
    CHECK(camera.pitchRadians() > -kQuarterTurnRadians);
    CHECK(camera.forward().y < -0.99f);
}

TEST_CASE(moveStaysParallelToFloorWhileLookingDown)
{
    FirstPersonCamera camera(glm::vec3(0.0f, 1.7f, 0.0f), 0.0f, -0.8f);
    camera.move(glm::vec2(0.0f, 1.0f), 2.0f);
    CHECK_VEC3_NEAR(camera.position(), glm::vec3(0.0f, 1.7f, -2.0f), kEpsilon);

    camera.move(glm::vec2(1.0f, 0.0f), 3.0f);
    CHECK_VEC3_NEAR(camera.position(), glm::vec3(3.0f, 1.7f, -2.0f), kEpsilon);
}

TEST_CASE(moveDiagonallyIsNotFaster)
{
    FirstPersonCamera camera(glm::vec3(0.0f), 0.0f, 0.0f);
    camera.move(glm::vec2(1.0f, 1.0f), 1.0f);
    CHECK_NEAR(glm::length(camera.position()), 1.0, kEpsilon);
}
