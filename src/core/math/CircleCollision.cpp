#include "core/math/CircleCollision.h"

#include <glm/geometric.hpp>

namespace {

constexpr float kMinDistance = 1e-6f;
// 장애물을 밀어낸 뒤 벽에 맞추면, 벽에 붙은 장애물 안으로 다시 들어갈 수 있다. 서로 밀어내다 자리를 찾도록
// 몇 번 반복한다 (벽과 장애물이 겹친 곳도 8 번이면 남는 겹침이 0.1 mm 아래로 줄어든다).
constexpr int kMaxPasses = 8;

// 겹친 장애물 밖으로 밀어낸다. 움직였으면 true.
bool pushOutOfObstacles(glm::vec2& position, float bodyRadius, const std::vector<Circle>& obstacles)
{
    bool moved = false;
    for (const Circle& obstacle : obstacles) {
        const glm::vec2 away = position - obstacle.center;
        const float distance = glm::length(away);
        const float minDistance = obstacle.radius + bodyRadius;
        if (distance < minDistance) {
            // 정확히 중심에 있으면 방향이 없으므로 +X 쪽으로 민다
            const glm::vec2 direction = distance > kMinDistance ? away / distance : glm::vec2(1.0f, 0.0f);
            position = obstacle.center + direction * minDistance;
            moved = true;
        }
    }
    return moved;
}

// 벽(경계 원) 안으로 되돌린다. 움직였으면 true.
bool keepInsideBoundary(glm::vec2& position, float bodyRadius, const Circle& boundary)
{
    const glm::vec2 fromCenter = position - boundary.center;
    const float distance = glm::length(fromCenter);
    const float maxDistance = boundary.radius - bodyRadius;
    if (distance > maxDistance && distance > kMinDistance) {
        position = boundary.center + fromCenter * (maxDistance / distance);
        return true;
    }
    return false;
}

}  // namespace

glm::vec2 pushOut(const glm::vec2& position, float bodyRadius, const CircleColliders& colliders)
{
    glm::vec2 result = position;
    for (int pass = 0; pass < kMaxPasses; ++pass) {
        const bool pushed = pushOutOfObstacles(result, bodyRadius, colliders.obstacles);
        // 벽은 매번 마지막에 맞춰, 끝까지 자리를 못 찾아도 전시관 밖으로는 나가지 않게 한다
        const bool clamped = keepInsideBoundary(result, bodyRadius, colliders.boundary);
        if (!pushed && !clamped) {
            break;
        }
    }
    return result;
}
