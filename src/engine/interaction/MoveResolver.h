// 물체를 옮길 때 다른 물체와 겹치지 않는 위치를 고른다. 겹침 검사는 함수로 받아서 메시 없이 테스트할 수 있다.
#pragma once

#include <glm/vec3.hpp>

#include <cstdint>
#include <functional>

enum class MoveOutcome : std::uint8_t {
    Reached,
    Slid,
    Stuck,
    Escaping,
};

struct MoveResult {
    glm::vec3 position{0.0f};
    MoveOutcome outcome = MoveOutcome::Reached;
};

MoveResult resolveMove(const glm::vec3& current, const glm::vec3& target,
                       const std::function<bool(const glm::vec3&)>& collidesAt);
