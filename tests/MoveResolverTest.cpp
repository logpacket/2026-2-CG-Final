#include "engine/interaction/MoveResolver.h"

#include "TestFramework.h"

namespace {

constexpr double kEpsilon = 1e-6;

// x 가 2 이상인 곳은 벽이다.
bool wallAtXTwo(const glm::vec3& position)
{
    return position.x >= 2.0f;
}

// x 나 z 가 2 이상인 곳은 벽이다 (모서리).
bool cornerAtTwo(const glm::vec3& position)
{
    return position.x >= 2.0f || position.z >= 2.0f;
}

}  // namespace

TEST_CASE(freeMoveReachesTarget)
{
    const MoveResult result = resolveMove(glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 1.0f), wallAtXTwo);
    CHECK(result.outcome == MoveOutcome::Reached);
    CHECK_VEC3_NEAR(result.position, glm::vec3(1.0f, 0.0f, 1.0f), kEpsilon);
}

TEST_CASE(blockedMoveSlidesAlongWall)
{
    const MoveResult result = resolveMove(glm::vec3(0.0f), glm::vec3(3.0f, 0.0f, 1.0f), wallAtXTwo);
    CHECK(result.outcome == MoveOutcome::Slid);
    CHECK_VEC3_NEAR(result.position, glm::vec3(0.0f, 0.0f, 1.0f), kEpsilon);
}

TEST_CASE(moveIntoCornerStaysPut)
{
    const glm::vec3 current(1.0f, 0.0f, 1.0f);
    const MoveResult result = resolveMove(current, glm::vec3(3.0f, 0.0f, 3.0f), cornerAtTwo);
    CHECK(result.outcome == MoveOutcome::Stuck);
    CHECK_VEC3_NEAR(result.position, current, kEpsilon);
}

TEST_CASE(partAlreadyOverlappingCanBePulledOut)
{
    const auto everywhere = [](const glm::vec3&) { return true; };
    const MoveResult result = resolveMove(glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f), everywhere);
    CHECK(result.outcome == MoveOutcome::Escaping);
    CHECK_VEC3_NEAR(result.position, glm::vec3(1.0f, 0.0f, 0.0f), kEpsilon);
}
