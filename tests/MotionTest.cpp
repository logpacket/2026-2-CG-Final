#include "engine/physics/Motion.h"

#include "TestFramework.h"

#include <cmath>

namespace {

constexpr float kFrameSeconds = 1.0f / 60.0f;
constexpr float kHalfSize = 0.5f;
constexpr PhysicsSettings kSettings{};

bool onFloor(const glm::vec3& position)
{
    return position.y - kHalfSize <= 0.0f;
}

bool wallAtXTwo(const glm::vec3& position)
{
    return position.x + kHalfSize >= 2.0f;
}

void run(glm::vec3& position, Motion& motion, int frames, float frameSeconds, const PhysicsSettings& settings,
         const std::function<bool(const glm::vec3&)>& collidesAt)
{
    for (int i = 0; i < frames; ++i) {
        stepMotion(position, motion, frameSeconds, settings, collidesAt);
    }
}

}  // namespace

TEST_CASE(fallingBodyBouncesThenRestsOnFloor)
{
    glm::vec3 position(0.0f, 5.0f, 0.0f);
    Motion motion{glm::vec3(0.0f), true};
    run(position, motion, 240, kFrameSeconds, kSettings, onFloor);
    CHECK(!motion.isAwake);
    CHECK_NEAR(position.y, kHalfSize, 0.01);
    CHECK_VEC3_NEAR(motion.velocity, glm::vec3(0.0f), 1e-6);
}

TEST_CASE(bounceReturnsUpwardWithLessSpeed)
{
    const float dropMeters = 2.0f;
    glm::vec3 position(0.0f, kHalfSize + dropMeters, 0.0f);
    Motion motion{glm::vec3(0.0f), true};
    for (int i = 0; i < 120 && motion.velocity.y <= 0.0f; ++i) {
        stepMotion(position, motion, kFrameSeconds, kSettings, onFloor);
    }
    const float impactSpeed = std::sqrt(2.0f * kSettings.gravity * dropMeters);
    CHECK_NEAR(motion.velocity.y, kSettings.restitution * impactSpeed, 0.3);
}

TEST_CASE(frictionStopsBodySlidingOnFloor)
{
    const float speed = 2.0f;
    glm::vec3 position(0.0f, kHalfSize + 0.001f, 0.0f);
    Motion motion{glm::vec3(speed, 0.0f, 0.0f), true};
    run(position, motion, 120, kFrameSeconds, kSettings, onFloor);
    CHECK(!motion.isAwake);
    const float stoppingMeters = speed * speed / (2.0f * kSettings.friction * kSettings.gravity);
    CHECK_NEAR(position.x, stoppingMeters, 0.05);
    CHECK_NEAR(position.y, kHalfSize, 0.01);
}

TEST_CASE(sideHitBouncesBackWithLessSpeed)
{
    PhysicsSettings floating = kSettings;
    floating.gravity = 0.0f;
    glm::vec3 position(0.0f);
    Motion motion{glm::vec3(3.0f, 0.0f, 0.0f), true};
    run(position, motion, 60, kFrameSeconds, floating, wallAtXTwo);
    CHECK_NEAR(motion.velocity.x, -3.0f * kSettings.restitution, 1e-5);
    CHECK(position.x + kHalfSize < 2.0f);
}

TEST_CASE(fastFallStopsOnThinFloorInsteadOfPassingThrough)
{
    const float halfHeight = 0.15f;
    const auto thinFloor = [halfHeight](const glm::vec3& position) {
        return position.y - halfHeight <= 0.0f && position.y + halfHeight >= -0.1f;
    };
    glm::vec3 position(0.0f, 10.3f, 0.0f);
    Motion motion{glm::vec3(0.0f, -kSettings.maxSpeed, 0.0f), true};
    run(position, motion, 30, 0.1f, kSettings, thinFloor);
    CHECK_NEAR(position.y, halfHeight, 0.01);
}

TEST_CASE(sleepingBodyDoesNotMove)
{
    glm::vec3 position(0.0f, 5.0f, 0.0f);
    Motion motion;
    run(position, motion, 10, kFrameSeconds, kSettings, onFloor);
    CHECK_VEC3_NEAR(position, glm::vec3(0.0f, 5.0f, 0.0f), 1e-6);
}
