#include "exhibition/exhibits/EngineAnimation.h"
#include "exhibition/exhibits/EngineCylinderLayout.h"
#include "TestFramework.h"

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace {

constexpr double kEpsilon = 1e-4;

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

TEST_CASE(inlineFourEnginePartCounts)
{
    const auto motion = calculateInlineFourEngineMotion(0.0f);

    CHECK(motion.cylinders.size() == 4);
    CHECK(motion.valves.size() == 16);
    CHECK(motion.camshafts.size() == 2);
    CHECK(motion.sparkPlugs.size() == 4);
}

TEST_CASE(inlineFourEnginePistonPhases)
{
    for (int i = 0; i < 36; ++i) {
        const float angle = glm::two_pi<float>() * static_cast<float>(i) / 36.0f;

        const auto motion = calculateInlineFourEngineMotion(angle);

        const auto p1 = apply(motion.cylinders[0].piston, kPistonPin);

        const auto p2 = apply(motion.cylinders[1].piston, kPistonPin);

        const auto p3 = apply(motion.cylinders[2].piston, kPistonPin);

        const auto p4 = apply(motion.cylinders[3].piston, kPistonPin);

        CHECK_NEAR(p1.y, p4.y, kEpsilon);
        CHECK_NEAR(p2.y, p3.y, kEpsilon);
    }

    const auto initial = calculateInlineFourEngineMotion(0.0f);

    CHECK(initial.cylinders[0].piston[3][1] < initial.cylinders[1].piston[3][1]);
}

TEST_CASE(inlineFourEngineCylinderSpacing)
{
    const auto motion = calculateInlineFourEngineMotion(1.0f);

    for (std::size_t i = 0; i < motion.cylinders.size(); ++i) {

        const glm::vec3 pistonPin = apply(motion.cylinders[i].piston, kPistonPin);

        CHECK_NEAR(pistonPin.x, kPistonPin.x, kEpsilon);

        CHECK_NEAR(pistonPin.z, kPistonPin.z + engine_layout::kCylinders[i].zOffset, kEpsilon);
    }
}

TEST_CASE(inlineFourEnginePreservesConnectingRodLength)
{
    const float originalLength = glm::distance(kCrankPin, kPistonPin);

    for (int step = 0; step < 36; ++step) {
        const float angle = glm::two_pi<float>() * static_cast<float>(step) / 36.0f;

        const auto motion = calculateInlineFourEngineMotion(angle);

        for (const auto& cylinder : motion.cylinders) {
            const glm::vec3 crankPin = apply(cylinder.connectingRod, kCrankPin);

            const glm::vec3 pistonPin = apply(cylinder.piston, kPistonPin);

            CHECK_NEAR(glm::distance(crankPin, pistonPin), originalLength, kEpsilon);

            CHECK_VEC3_NEAR(apply(cylinder.connectingRod, kPistonPin), pistonPin, kEpsilon);
        }
    }
}

TEST_CASE(inlineFourEngineCamshaftSpeed)
{
    const auto motion = calculateInlineFourEngineMotion(glm::two_pi<float>());

    checkMatrixNear(motion.crankshaft, glm::mat4(1.0f));

    for (const auto& camshaft : motion.camshafts) {
        CHECK_NEAR(camshaft[0][0], -1.0f, kEpsilon);
        CHECK_NEAR(camshaft[1][1], -1.0f, kEpsilon);
        CHECK_NEAR(camshaft[2][2], 1.0f, kEpsilon);
    }
}

TEST_CASE(inlineFourEngineCamshaftSpacing)
{
    const auto motion = calculateInlineFourEngineMotion(2.0f);

    const glm::vec3 first = apply(motion.camshafts[0], glm::vec3(0.0f));

    const glm::vec3 second = apply(motion.camshafts[1], glm::vec3(0.0f));

    CHECK_VEC3_NEAR(second - first, engine_layout::kCamshaftOffsets[1] - engine_layout::kCamshaftOffsets[0],
                    kEpsilon);
}

TEST_CASE(inlineFourEngineSparkPlugsRemainFixed)
{
    const auto first = calculateInlineFourEngineMotion(0.0f);

    const auto second = calculateInlineFourEngineMotion(3.0f);

    for (std::size_t i = 0; i < first.sparkPlugs.size(); ++i) {

        checkMatrixNear(first.sparkPlugs[i], second.sparkPlugs[i]);
    }
}

TEST_CASE(inlineFourEngineValveDistribution)
{
    for (std::size_t cylinder = 0; cylinder < engine_layout::kCylinderCount; ++cylinder) {

        int intakeCount = 0;
        int exhaustCount = 0;

        for (const auto& valve : engine_layout::kValves) {
            if (valve.cylinder != cylinder) {
                continue;
            }

            if (valve.secondBank) {
                ++exhaustCount;
            } else {
                ++intakeCount;
            }
        }

        CHECK(intakeCount == 2);
        CHECK(exhaustCount == 2);
    }
}

TEST_CASE(inlineFourEngineValveLiftRange)
{
    for (int step = 0; step < 72; ++step) {
        const float angle = 4.0f * glm::pi<float>() * static_cast<float>(step) / 72.0f;

        const auto motion = calculateInlineFourEngineMotion(angle);

        for (std::size_t i = 0; i < motion.valves.size(); ++i) {

            const float lift = engine_layout::kValves[i].offset.y - motion.valves[i].valve[3][1];

            CHECK(lift >= -kEpsilon);
            CHECK(lift <= 0.10f + kEpsilon);

            CHECK(motion.valves[i].spring[1][1] > 0.0f);

            CHECK(motion.valves[i].spring[1][1] <= 1.0f + kEpsilon);
        }
    }
}

TEST_CASE(inlineFourEngineValveTiming)
{
    const float pi = glm::pi<float>();

    for (std::size_t i = 0; i < engine_layout::kValves.size(); ++i) {

        const auto& valve = engine_layout::kValves[i];

        const auto& cylinder = engine_layout::kCylinders[valve.cylinder];

        const float angle = cylinder.firingPhase + (valve.secondBank ? 0.5f * pi : 1.5f * pi);

        const auto motion = calculateInlineFourEngineMotion(angle);

        const float lift = valve.offset.y - motion.valves[i].valve[3][1];

        CHECK_NEAR(lift, 0.10f, kEpsilon);
    }
}

TEST_CASE(inlineFourEngineCompletesFourStrokeCycle)
{
    const auto first = calculateInlineFourEngineMotion(0.0f);

    const auto last = calculateInlineFourEngineMotion(4.0f * glm::pi<float>());

    checkMatrixNear(first.crankshaft, last.crankshaft);

    for (std::size_t i = 0; i < first.cylinders.size(); ++i) {

        checkMatrixNear(first.cylinders[i].piston, last.cylinders[i].piston);

        checkMatrixNear(first.cylinders[i].connectingRod, last.cylinders[i].connectingRod);
    }

    for (std::size_t i = 0; i < first.valves.size(); ++i) {

        checkMatrixNear(first.valves[i].valve, last.valves[i].valve);

        checkMatrixNear(first.valves[i].spring, last.valves[i].spring);
    }

    for (std::size_t i = 0; i < first.camshafts.size(); ++i) {

        checkMatrixNear(first.camshafts[i], last.camshafts[i]);
    }
}

TEST_CASE(inlineFourEngineRestoresInitialStateOnStop)
{
    EngineAnimation animation;

    animation.start();
    animation.update(0.7f);
    animation.stop();

    const auto actual = animation.inlineFourMotion();

    const auto expected = calculateInlineFourEngineMotion(0.0f);

    CHECK(!animation.isRunning());

    checkMatrixNear(actual.crankshaft, expected.crankshaft);

    for (std::size_t i = 0; i < actual.cylinders.size(); ++i) {

        checkMatrixNear(actual.cylinders[i].piston, expected.cylinders[i].piston);

        checkMatrixNear(actual.cylinders[i].connectingRod, expected.cylinders[i].connectingRod);
    }

    for (std::size_t i = 0; i < actual.valves.size(); ++i) {

        checkMatrixNear(actual.valves[i].valve, expected.valves[i].valve);

        checkMatrixNear(actual.valves[i].spring, expected.valves[i].spring);
    }
}
