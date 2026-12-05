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
    explicit PartInteraction(float floorHalfSizeMeters);

    void update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap);

    std::optional<std::size_t> selected() const { return selected_; }
    bool isBlocked() const { return isBlocked_; }

private:
    void grabUnderCursor(const Ray& cursorRay, const ExhibitSet& exhibits);
    glm::vec3 clampToFloor(const glm::vec3& position) const;

    float floorHalfSizeMeters_ = 0.0f;
    PartDragger dragger_;
    std::optional<std::size_t> selected_;
    bool isBlocked_ = false;
};
