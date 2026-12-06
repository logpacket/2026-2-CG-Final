#include "exhibition/exhibits/PartInteraction.h"

#include "exhibition/room/ExhibitionRoom.h"

#include <glm/vec3.hpp>

void PartInteraction::update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits,
                             bool avoidOverlap)
{
    if (input.leftButton.pressed) {
        grabUnderCursor(cursorRay, exhibits);
    }
    if (input.leftButton.released) {
        if (const std::optional<std::size_t> part = held(); part.has_value()) {
            exhibits.drop(*part);
        }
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
    const MoveOutcome outcome = exhibits.moveTo(*selected_, clampToRoomFloor(*target), avoidOverlap);
    isBlocked_ = outcome != MoveOutcome::Reached;
}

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
