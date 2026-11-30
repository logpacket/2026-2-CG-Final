#include "engine/scene/OrbitCamera.h"

#include "TestFramework.h"

#include <cmath>

namespace {

constexpr double kEpsilon = 1e-4;
constexpr float kQuarterTurnRadians = 1.5707963f;

}  // namespace

TEST_CASE(orbitCameraWithZeroYawLooksFromPlusZ)
{
    const OrbitCamera orbit(glm::vec3(0.0f, 1.0f, 0.0f), 0.0f, 0.5f, 10.0f);
    const glm::vec3 expected(0.0f, 1.0f + 10.0f * std::sin(0.5f), 10.0f * std::cos(0.5f));
    CHECK_VEC3_NEAR(orbit.position(), expected, kEpsilon);

    Camera camera;
    orbit.apply(camera);
    CHECK_VEC3_NEAR(camera.position, expected, kEpsilon);
    CHECK_VEC3_NEAR(camera.target, glm::vec3(0.0f, 1.0f, 0.0f), kEpsilon);
}

TEST_CASE(orbitKeepsCameraAboveFloorAndBelowZenith)
{
    OrbitCamera orbit(glm::vec3(0.0f), 0.0f, 0.5f, 10.0f);
    orbit.orbit(0.0f, -10.0f);
    CHECK(orbit.pitchRadians() > 0.0f);
    CHECK(orbit.position().y > 0.0f);

    orbit.orbit(0.0f, 10.0f);
    CHECK(orbit.pitchRadians() < kQuarterTurnRadians);
}

TEST_CASE(zoomScalesDistanceWithinRange)
{
    OrbitCamera orbit(glm::vec3(0.0f), 0.0f, 0.5f, 10.0f);
    orbit.zoom(1.0f);
    CHECK_NEAR(orbit.distanceMeters(), 9.0, kEpsilon);

    orbit.zoom(100.0f);
    const float nearest = orbit.distanceMeters();
    orbit.zoom(-200.0f);
    CHECK(nearest > 0.0f);
    CHECK(orbit.distanceMeters() > 9.0f);
    CHECK(orbit.distanceMeters() < 1000.0f);
}

TEST_CASE(panMovesTargetAlongScreenAxesOnFloor)
{
    OrbitCamera front(glm::vec3(0.0f), 0.0f, 0.5f, 10.0f);
    front.pan(glm::vec2(1.0f, 0.0f), 2.0f);  // 오른쪽
    front.pan(glm::vec2(0.0f, 1.0f), 3.0f);  // 화면 안쪽 (-Z)
    CHECK_VEC3_NEAR(front.target(), glm::vec3(2.0f, 0.0f, -3.0f), kEpsilon);

    // +X 쪽에서 볼 때 화면 오른쪽은 -Z 다.
    OrbitCamera side(glm::vec3(0.0f), kQuarterTurnRadians, 0.5f, 10.0f);
    side.pan(glm::vec2(1.0f, 0.0f), 1.0f);
    CHECK_VEC3_NEAR(side.target(), glm::vec3(0.0f, 0.0f, -1.0f), kEpsilon);
}
