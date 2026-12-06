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

TEST_CASE(heavierPartIsPushedMoreSlowly)
{
    const glm::vec3 pusherVelocity(1.0f, 0.0f, 0.0f);
    const std::optional<glm::vec3> sameMass = pushedVelocity(10.0f, 10.0f, pusherVelocity, kSettings);
    const std::optional<glm::vec3> heavier = pushedVelocity(10.0f, 25.0f, pusherVelocity, kSettings);
    CHECK(sameMass.has_value() && heavier.has_value());
    CHECK_NEAR(sameMass.value_or(glm::vec3(0.0f)).x, 0.5f * (1.0f + kSettings.restitution), 1e-5);
    CHECK(heavier.value_or(glm::vec3(1.0f)).x < sameMass.value_or(glm::vec3(0.0f)).x);
}

TEST_CASE(partTooHeavyForPusherIsNotPushed)
{
    const glm::vec3 pusherVelocity(1.0f, 0.0f, 0.0f);
    CHECK(!pushedVelocity(10.0f, 10.0f * kSettings.maxPushMassRatio + 1.0f, pusherVelocity, kSettings)
               .has_value());
    CHECK(!pushedVelocity(0.0f, 1.0f, pusherVelocity, kSettings).has_value());
}

TEST_CASE(lightPartIsPushedNoFasterThanLimit)
{
    const std::optional<glm::vec3> velocity =
        pushedVelocity(100.0f, 1.0f, glm::vec3(10.0f, 0.0f, 0.0f), kSettings);
    CHECK_NEAR(velocity.value_or(glm::vec3(0.0f)).x, kSettings.maxPushSpeed, 1e-5);
}
