// 왼쪽 버튼으로 부품을 골라 바닥 위에서 끌어 옮긴다. 무엇을 골랐는지, 끌다가 부딪혔는지를 화면 표시용으로 알려 준다.
#pragma once

#include "core/InputState.h"
#include "core/math/Ray.h"
#include "engine/interaction/PartDragger.h"
#include "exhibition/exhibits/ExhibitSet.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>

class PartInteraction {
public:
    // 부품 위치는 바닥 (-floorHalfSizeMeters ~ +floorHalfSizeMeters) 안에 둔다.
    explicit PartInteraction(float floorHalfSizeMeters);

    // input 은 UI 가 가져간 입력을 걸러 낸 값이다 (withoutNewMouseInput).
    // cursorRay 는 이번 프레임 커서를 지나는 월드 광선이다. avoidOverlap 이면 끌고 있는 부품이 다른 부품을 뚫지 않는다.
    void update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap);

    std::optional<std::size_t> selected() const { return selected_; }
    // 끌고 있는 부품이 다른 부품에 부딪혔다 (MoveOutcome::Reached 가 아니다)
    bool isBlocked() const { return isBlocked_; }

private:
    void grabUnderCursor(const Ray& cursorRay, const ExhibitSet& exhibits);
    glm::vec3 clampToFloor(const glm::vec3& position) const;

    float floorHalfSizeMeters_ = 0.0f;
    PartDragger dragger_;
    std::optional<std::size_t> selected_;  // 집은 부품은 늘 선택된 부품이다
    bool isBlocked_ = false;
};
