// 물체를 옮길 때 다른 물체와 겹치지 않는 위치를 고른다. 겹침 검사는 함수로 받아서 메시 없이 테스트할 수 있다.
#pragma once

#include <glm/vec3.hpp>

#include <cstdint>
#include <functional>

enum class MoveOutcome : std::uint8_t {
    Reached,   // target 까지 겹치지 않고 갔다
    Slid,      // target 에서는 겹쳐서 x 나 z 한 축으로만 움직였다 (벽을 따라 미끄러짐)
    Stuck,     // 어느 쪽으로 움직여도 겹쳐서 제자리에 있다
    Escaping,  // 처음부터 겹쳐 있어서, 떼어 낼 수 있게 겹치더라도 target 으로 옮겼다
};

struct MoveResult {
    glm::vec3 position{0.0f};  // 실제로 옮길 위치
    MoveOutcome outcome = MoveOutcome::Reached;
};

// current 에서 target 으로 옮긴다. target 에서 겹치면 x 만, z 만 움직여 보고 겹치지 않는 쪽을 고른다.
// 그래서 벽에 비스듬히 밀면 벽을 따라 미끄러진다. 셋 다 겹치면 제자리에 둔다. 어떻게 됐는지는 outcome 에 담는다.
// 주의: 한 번에 멀리 옮기면 얇은 물체를 건너뛸 수 있다. 드래그처럼 프레임마다 조금씩 옮길 때 쓴다.
MoveResult resolveMove(const glm::vec3& current, const glm::vec3& target,
                       const std::function<bool(const glm::vec3&)>& collidesAt);
