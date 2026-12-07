#include "core/math/CircleCollision.h"

#include "TestFramework.h"

#include <glm/geometric.hpp>

namespace {

constexpr double kEpsilon = 1e-4;
constexpr float kBodyRadius = 0.5f;

CircleColliders hall()
{
    CircleColliders colliders;
    colliders.boundary = {glm::vec2(0.0f), 10.0f};
    colliders.obstacles = {{glm::vec2(5.0f, 0.0f), 1.0f}};
    return colliders;
}

}  // namespace

TEST_CASE(pushOutLeavesFreePositionAlone)
{
    const glm::vec2 result = pushOut(glm::vec2(-3.0f, 2.0f), kBodyRadius, hall());
    CHECK_NEAR(result.x, -3.0, kEpsilon);
    CHECK_NEAR(result.y, 2.0, kEpsilon);
}

TEST_CASE(pushOutKeepsBodyInsideBoundary)
{
    const glm::vec2 result = pushOut(glm::vec2(0.0f, 12.0f), kBodyRadius, hall());
    CHECK_NEAR(result.x, 0.0, kEpsilon);
    CHECK_NEAR(result.y, 9.5, kEpsilon);
}

TEST_CASE(pushOutMovesBodyToObstacleEdgeAlongNormal)
{
    // 장애물에 비스듬히 파고든 경우: 중심에서 바깥 방향으로만 밀려 표면을 따라 미끄러진다
    const glm::vec2 result = pushOut(glm::vec2(4.0f, 0.5f), kBodyRadius, hall());
    CHECK_NEAR(glm::length(result - glm::vec2(5.0f, 0.0f)), 1.5, kEpsilon);
    CHECK(result.x < 5.0f);
    CHECK(result.y > 0.5f);
}

TEST_CASE(pushOutWithoutCollidersDoesNothing)
{
    const glm::vec2 result = pushOut(glm::vec2(1000.0f, -1000.0f), kBodyRadius, CircleColliders{});
    CHECK_NEAR(result.x, 1000.0, kEpsilon);
    CHECK_NEAR(result.y, -1000.0, kEpsilon);
}

TEST_CASE(pushOutDoesNotEndInsideObstacleTouchingBoundary)
{
    // 벽에 붙은 장애물: 장애물에서 밀려나면 벽 밖이고, 벽 안으로 되돌리면 다시 장애물 안이 되는 자리
    CircleColliders colliders;
    colliders.boundary = {glm::vec2(0.0f), 10.0f};
    colliders.obstacles = {{glm::vec2(9.0f, 0.0f), 1.5f}};

    const glm::vec2 result = pushOut(glm::vec2(9.6f, 0.3f), kBodyRadius, colliders);
    CHECK(glm::length(result) <= 9.5f + 1e-4f);                                  // 벽 안
    CHECK(glm::length(result - glm::vec2(9.0f, 0.0f)) >= 2.0f - 1e-3f);          // 장애물 밖
}
