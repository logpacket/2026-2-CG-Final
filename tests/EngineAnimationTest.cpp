#include "exhibition/exhibits/EngineAnimation.h"

#include "TestFramework.h"

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace {

constexpr double kEpsilon = 1e-5;

constexpr glm::vec3 kCrankshaftCenter{-0.108412f, -0.449726f, 0.0f};

constexpr glm::vec3 kCrankPin{-0.105838f, -1.193100f, -1.797948f};

constexpr glm::vec3 kPistonPin{-0.105838f, 0.577450f, -1.797948f};

glm::vec3 apply(const glm::mat4& matrix, const glm::vec3& point)
{
    return glm::vec3(matrix * glm::vec4(point, 1.0f));
}

void checkMatrixNear(const glm::mat4& actual, const glm::mat4& expected)
{
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            CHECK_NEAR(actual[column][row], expected[column][row], kEpsilon);
        }
    }
}

}  // namespace

TEST_CASE(engineAnimationStartsStopped)
{
    const EngineAnimation animation;

    CHECK(!animation.isRunning());
    CHECK_NEAR(animation.rpm(), 60.0f, kEpsilon);
}

TEST_CASE(engineAnimationStartsAndStops)
{
    EngineAnimation animation;

    animation.start();
    CHECK(animation.isRunning());

    animation.stop();
    CHECK(!animation.isRunning());
}

TEST_CASE(engineAnimationClampsRpm)
{
    EngineAnimation animation;

    animation.setRpm(0.0f);
    CHECK_NEAR(animation.rpm(), 10.0f, kEpsilon);

    animation.setRpm(300.0f);
    CHECK_NEAR(animation.rpm(), 180.0f, kEpsilon);

    animation.setRpm(90.0f);
    CHECK_NEAR(animation.rpm(), 90.0f, kEpsilon);
}

TEST_CASE(engineAnimationInitialMotionIsIdentity)
{
    const EngineMotion motion = calculateEngineMotion(0.0f);
    const glm::mat4 identity(1.0f);

    checkMatrixNear(motion.crankshaft, identity);
    checkMatrixNear(motion.piston, identity);
    checkMatrixNear(motion.connectingRod, identity);
    checkMatrixNear(motion.camshaft, identity);
    checkMatrixNear(motion.valve, identity);
    checkMatrixNear(motion.valveSpring, identity);
}

TEST_CASE(engineAnimationDoesNotMoveWhenStopped)
{
    EngineAnimation animation;

    animation.update(1.0f);

    checkMatrixNear(animation.motion().crankshaft, glm::mat4(1.0f));
}

TEST_CASE(engineAnimationUpdatesUsingDeltaTime)
{
    EngineAnimation animation;

    animation.setRpm(60.0f);
    animation.start();
    animation.update(0.25f);

    const EngineMotion expected = calculateEngineMotion(glm::half_pi<float>());

    checkMatrixNear(animation.motion().crankshaft, expected.crankshaft);
}

TEST_CASE(engineAnimationPreservesCrankshaftCenter)
{
    const EngineMotion motion = calculateEngineMotion(glm::half_pi<float>());

    CHECK_VEC3_NEAR(apply(motion.crankshaft, kCrankshaftCenter), kCrankshaftCenter, kEpsilon);
}

TEST_CASE(engineAnimationPistonMovesOnlyAlongYAxis)
{
    const EngineMotion motion = calculateEngineMotion(glm::pi<float>());

    const glm::vec3 pistonPin = apply(motion.piston, kPistonPin);

    CHECK_NEAR(pistonPin.x, kPistonPin.x, kEpsilon);
    CHECK_NEAR(pistonPin.z, kPistonPin.z, kEpsilon);

    CHECK(pistonPin.y > kPistonPin.y);
}

TEST_CASE(engineAnimationPreservesConnectingRodLength)
{
    const float originalLength = glm::distance(kCrankPin, kPistonPin);

    for (int i = 0; i < 36; ++i) {
        const float angle = glm::two_pi<float>() * static_cast<float>(i) / 36.0f;

        const EngineMotion motion = calculateEngineMotion(angle);

        const glm::vec3 crankPin = apply(motion.crankshaft, kCrankPin);

        const glm::vec3 pistonPin = apply(motion.piston, kPistonPin);

        CHECK_NEAR(glm::distance(crankPin, pistonPin), originalLength, kEpsilon);

        CHECK_VEC3_NEAR(apply(motion.connectingRod, kCrankPin), crankPin, kEpsilon);

        CHECK_VEC3_NEAR(apply(motion.connectingRod, kPistonPin), pistonPin, kEpsilon);
    }
}

TEST_CASE(engineAnimationCamshaftRotatesAtHalfSpeed)
{
    const EngineMotion motion = calculateEngineMotion(glm::two_pi<float>());

    const glm::mat4 identity(1.0f);

    checkMatrixNear(motion.crankshaft, identity);

    CHECK_NEAR(motion.camshaft[0][0], -1.0f, kEpsilon);
    CHECK_NEAR(motion.camshaft[1][1], -1.0f, kEpsilon);
    CHECK_NEAR(motion.camshaft[2][2], 1.0f, kEpsilon);
}

TEST_CASE(engineAnimationValveOpensAndSpringCompresses)
{
    const EngineMotion motion = calculateEngineMotion(glm::two_pi<float>());

    CHECK(motion.valve[3][1] < 0.0f);
    CHECK(motion.valveSpring[1][1] < 1.0f);
    CHECK(motion.valveSpring[1][1] > 0.0f);
}

TEST_CASE(engineAnimationCompletesFourStrokeCycle)
{
    const EngineMotion motion = calculateEngineMotion(glm::two_pi<float>() * 2.0f);

    const glm::mat4 identity(1.0f);

    checkMatrixNear(motion.crankshaft, identity);
    checkMatrixNear(motion.piston, identity);
    checkMatrixNear(motion.connectingRod, identity);
    checkMatrixNear(motion.camshaft, identity);
    checkMatrixNear(motion.valve, identity);
    checkMatrixNear(motion.valveSpring, identity);
}

TEST_CASE(engineAnimationIsIndependentOfFrameStep)
{
    EngineAnimation first;
    EngineAnimation second;

    first.start();
    second.start();

    first.update(0.5f);

    for (int i = 0; i < 4; ++i) {
        second.update(0.125f);
    }

    checkMatrixNear(first.motion().crankshaft, second.motion().crankshaft);

    checkMatrixNear(first.motion().piston, second.motion().piston);
}

TEST_CASE(engineAnimationRestoresInitialMotionOnStop)
{
    EngineAnimation animation;

    animation.start();
    animation.update(0.7f);
    animation.stop();

    const EngineMotion motion = animation.motion();
    const glm::mat4 identity(1.0f);

    checkMatrixNear(motion.crankshaft, identity);
    checkMatrixNear(motion.piston, identity);
    checkMatrixNear(motion.connectingRod, identity);
    checkMatrixNear(motion.camshaft, identity);
    checkMatrixNear(motion.valve, identity);
    checkMatrixNear(motion.valveSpring, identity);
}
