#include "core/math/CircleCollision.h"

#include <glm/geometric.hpp>

namespace {

constexpr float kMinDistance = 1e-6f;

}  // namespace

glm::vec2 pushOut(const glm::vec2& position, float bodyRadius, const CircleColliders& colliders)
{
    glm::vec2 result = position;
    for (const Circle& obstacle : colliders.obstacles) {
        const glm::vec2 away = result - obstacle.center;
        const float distance = glm::length(away);
        const float minDistance = obstacle.radius + bodyRadius;
        if (distance < minDistance) {
            // 정확히 중심에 있으면 방향이 없으므로 +X 쪽으로 민다
            const glm::vec2 direction = distance > kMinDistance ? away / distance : glm::vec2(1.0f, 0.0f);
            result = obstacle.center + direction * minDistance;
        }
    }
    // 벽은 마지막에 맞춰, 장애물에 밀려도 벽 밖으로 나가지 않게 한다
    const glm::vec2 fromCenter = result - colliders.boundary.center;
    const float distance = glm::length(fromCenter);
    const float maxDistance = colliders.boundary.radius - bodyRadius;
    if (distance > maxDistance && distance > kMinDistance) {
        result = colliders.boundary.center + fromCenter * (maxDistance / distance);
    }
    return result;
}
