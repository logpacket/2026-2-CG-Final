#include "exhibition/exhibits/PartInteraction.h"

#include <glm/common.hpp>

PartInteraction::PartInteraction(float floorHalfSizeMeters) : floorHalfSizeMeters_(floorHalfSizeMeters) {}

void PartInteraction::update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits,
                             bool avoidOverlap)
{
    if (input.leftButton.pressed) {
        grabUnderCursor(cursorRay, exhibits);
    }
    if (input.leftButton.released) {
        dragger_.release();
        isBlocked_ = false;
    }
    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return;
    }
    const std::optional<glm::vec3> target = dragger_.dragTo(cursorRay);
    if (!target.has_value()) {
        return;
    }
    const MoveOutcome outcome = exhibits.moveTo(*selected_, clampToFloor(*target), avoidOverlap);
    isBlocked_ = outcome != MoveOutcome::Reached;
}

// 빈 곳을 누르면 선택을 풀고, 부품을 누르면 그 부품을 고르고 집는다.
void PartInteraction::grabUnderCursor(const Ray& cursorRay, const ExhibitSet& exhibits)
{
    const std::optional<ExhibitHit> hit = exhibits.pick(cursorRay);
    if (!hit.has_value()) {
        selected_.reset();
        dragger_.release();
        return;
    }
    selected_ = hit->index;
    dragger_.grab(cursorRay.at(hit->distance), exhibits[hit->index].transform.position);
}

glm::vec3 PartInteraction::clampToFloor(const glm::vec3& position) const
{
    return {glm::clamp(position.x, -floorHalfSizeMeters_, floorHalfSizeMeters_), position.y,
            glm::clamp(position.z, -floorHalfSizeMeters_, floorHalfSizeMeters_)};
}
