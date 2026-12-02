#include "engine/interaction/MoveResolver.h"

MoveResult resolveMove(const glm::vec3& current, const glm::vec3& target,
                       const std::function<bool(const glm::vec3&)>& collidesAt)
{
    if (!collidesAt(target)) {
        return {target, MoveOutcome::Reached};
    }
    const glm::vec3 alongX(target.x, current.y, current.z);
    if (!collidesAt(alongX)) {
        return {alongX, MoveOutcome::Slid};
    }
    const glm::vec3 alongZ(current.x, current.y, target.z);
    if (!collidesAt(alongZ)) {
        return {alongZ, MoveOutcome::Slid};
    }
    // 지금 자리부터 겹쳐 있으면(충돌 처리를 끈 채 겹쳐 놓고 다시 켰을 때) 떼어 낼 수 있게 그대로 옮긴다.
    if (collidesAt(current)) {
        return {target, MoveOutcome::Escaping};
    }
    return {current, MoveOutcome::Stuck};
}
