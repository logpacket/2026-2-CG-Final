#include "exhibition/exhibits/PartInteraction.h"

#include "exhibition/exhibits/AssemblyPlacement.h"
#include "exhibition/exhibits/AssemblySlots.h"
#include "exhibition/exhibits/PartIds.h"
#include "exhibition/room/ExhibitionRoom.h"

#include <glm/common.hpp>
#include <glm/vec3.hpp>

#include <optional>
#include <vector>

namespace {

constexpr float kStandGapMeters = 0.01f;

std::vector<PartMove> movesTo(const ExhibitSet& exhibits, const std::vector<std::size_t>& indices,
                              const std::vector<Transform>& targets)
{
    std::vector<PartMove> moves;
    moves.reserve(indices.size());
    for (const std::size_t index : indices) {
        moves.push_back({index, exhibits[index].transform, targets[index]});
    }
    return moves;
}

std::vector<Transform> currentTransforms(const ExhibitSet& exhibits)
{
    std::vector<Transform> transforms;
    transforms.reserve(exhibits.size());
    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        transforms.push_back(exhibits[i].transform);
    }
    return transforms;
}

std::optional<std::size_t> indexOf(const ExhibitSet& exhibits, const PartId& partId)
{
    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        if (exhibits.id(i) == partId) {
            return i;
        }
    }
    return std::nullopt;
}

}  // namespace

PartInteraction::PartInteraction()
{
    assembly_.setSlots(assemblySlots());
}

std::vector<std::size_t> PartInteraction::heldIndices(const ExhibitSet& exhibits) const
{
    if (!isGrabbing() || !selected_.has_value()) {
        return {};
    }
    return assemblyGroupIndices(exhibits, assembly_, exhibits.id(*selected_));
}

void PartInteraction::update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits,
                             bool avoidOverlap, float deltaSeconds)
{
    if (tween_.isRunning()) {
        for (const PartPose& pose : tween_.update(deltaSeconds)) {
            exhibits.setTransform(pose.index, pose.transform);
        }
        return;
    }

    if (autoAssembling_) {
        updateAutoAssembly(exhibits, avoidOverlap);
        return;
    }

    if (input.leftButton.pressed) {
        isBlocked_ = false;
        grabUnderCursor(cursorRay, exhibits, avoidOverlap);
    }

    if (input.leftButton.released) {
        releaseSelected(cursorRay, exhibits, avoidOverlap);
    }

    if (dragger_.isGrabbing() && selected_.has_value()) {
        dragSelected(cursorRay, exhibits, avoidOverlap);
    }
}

void PartInteraction::grabUnderCursor(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap)
{
    candidateSlot_.reset();

    const std::optional<ExhibitHit> hit = exhibits.pick(cursorRay);
    if (!hit.has_value()) {
        selected_.reset();
        dragger_.release();
        return;
    }

    selected_ = hit->index;
    const PartId& partId = exhibits.id(hit->index);
    if (assembly_.isAttached(partId) && !assembly_.detach(partId)) {
        return;
    }

    exhibits.liftGroupForDrag(hit->index, assemblyGroupIndices(exhibits, assembly_, partId), avoidOverlap);
    dragger_.grab(cursorRay.at(hit->distance), exhibits[hit->index].transform.position);
}

void PartInteraction::releaseSelected(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap)
{
    isBlocked_ = false;

    if (dragger_.isGrabbing() && selected_.has_value()) {
        const std::size_t index = *selected_;
        const std::optional<std::size_t> slot = findAssemblySlot(exhibits, assembly_, index, cursorRay);
        if (slot.has_value()) {
            isBlocked_ = !startAssemblyAnimation(exhibits, index, *slot, avoidOverlap);
        } else {
            exhibits.settleGroupOnSupport(
                index, assemblyGroupIndices(exhibits, assembly_, exhibits.id(index)), avoidOverlap);
        }
    }

    dragger_.release();
    candidateSlot_.reset();
}

void PartInteraction::dragSelected(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap)
{
    const std::optional<glm::vec3> target = dragger_.dragTo(cursorRay);
    if (!target.has_value()) {
        candidateSlot_.reset();
        return;
    }

    const std::size_t index = *selected_;
    candidateSlot_ = findAssemblySlot(exhibits, assembly_, index, cursorRay);

    // 붙일 슬롯이 보이면 부모 부품과 맞닿아야 하므로 부모와는 겹쳐도 막지 않는다.
    std::vector<std::size_t> ignored;
    if (candidateSlot_.has_value()) {
        if (const std::optional<std::size_t> parent =
                indexOf(exhibits, assembly_.slots()[*candidateSlot_].parentId)) {
            ignored.push_back(*parent);
        }
    }

    const std::vector<std::size_t> members = assemblyGroupIndices(exhibits, assembly_, exhibits.id(index));
    const glm::vec3 clampedTarget = clampToRoomFloor(*target);
    const MoveOutcome outcome =
        members.size() == 1 && ignored.empty()
            ? exhibits.moveTo(index, clampedTarget, avoidOverlap)
            : exhibits.moveGroupTo(index, clampedTarget, avoidOverlap, members, ignored);
    isBlocked_ = outcome != MoveOutcome::Reached;
}

bool PartInteraction::startAssemblyAnimation(ExhibitSet& exhibits, std::size_t partIndex,
                                             std::size_t slotIndex, bool avoidOverlap)
{
    const std::optional<std::vector<Transform>> targets =
        assembledTransforms(exhibits, assembly_, partIndex, slotIndex);
    if (!targets.has_value()) {
        return false;
    }

    const PartId& partId = exhibits.id(partIndex);
    Assembly attached = assembly_;
    if (!attached.attach(partId, slotIndex)) {
        return false;
    }

    const std::vector<std::size_t> members = assemblyGroupIndices(exhibits, attached, partId);
    if (avoidOverlap && !exhibits.canPlaceGroup(members, *targets)) {
        return false;
    }

    assembly_ = attached;
    tween_.start(movesTo(exhibits, members, *targets));
    return true;
}

std::optional<Transform> PartInteraction::previewTransform(const ExhibitSet& exhibits) const
{
    if (!dragger_.isGrabbing() || !selected_.has_value() || !candidateSlot_.has_value()) {
        return std::nullopt;
    }
    const std::optional<std::vector<Transform>> targets =
        assembledTransforms(exhibits, assembly_, *selected_, *candidateSlot_);
    if (!targets.has_value()) {
        return std::nullopt;
    }
    return (*targets)[*selected_];
}

void PartInteraction::rememberInitialTransforms(const ExhibitSet& exhibits)
{
    initialTransforms_ = currentTransforms(exhibits);
}

void PartInteraction::startAutoAssembly(ExhibitSet& exhibits, const Aabb& standBounds, bool avoidOverlap)
{
    if (isBusy() || isGrabbing() || standBounds.isEmpty()) {
        return;
    }

    selected_.reset();
    candidateSlot_.reset();
    isBlocked_ = false;

    const std::optional<std::size_t> rootIndex = indexOf(exhibits, kCylinderBlockId);
    if (!rootIndex.has_value()) {
        return;
    }

    const std::vector<std::size_t> members = assemblyGroupIndices(exhibits, assembly_, kCylinderBlockId);
    const Aabb rootBounds = worldBounds(exhibits[*rootIndex]);
    if (rootBounds.isEmpty()) {
        return;
    }

    float lowestY = rootBounds.min.y;
    for (const std::size_t index : members) {
        const Aabb bounds = worldBounds(exhibits[index]);
        if (!bounds.isEmpty()) {
            lowestY = glm::min(lowestY, bounds.min.y);
        }
    }

    // 실린더 블록과 이미 붙은 부품을 먼저 가운데 엔진 받침대 위로 옮긴 뒤, 나머지를 하나씩 붙인다.
    const glm::vec3 offset{standBounds.center().x - rootBounds.center().x,
                           standBounds.max.y + kStandGapMeters - lowestY,
                           standBounds.center().z - rootBounds.center().z};
    std::vector<Transform> targets = currentTransforms(exhibits);
    for (const std::size_t index : members) {
        targets[index].position += offset;
    }

    if (avoidOverlap && !exhibits.canPlaceGroup(members, targets)) {
        selected_ = rootIndex;
        isBlocked_ = true;
        return;
    }

    tween_.start(movesTo(exhibits, members, targets));
    autoAssembling_ = true;
}

void PartInteraction::updateAutoAssembly(ExhibitSet& exhibits, bool avoidOverlap)
{
    const std::vector<AssemblySlot>& slots = assembly_.slots();
    bool hasRemaining = false;

    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (assembly_.isSlotOccupied(i)) {
            continue;
        }
        hasRemaining = true;

        const std::optional<std::size_t> partIndex = indexOf(exhibits, slots[i].partId);
        if (!partIndex.has_value()) {
            continue;
        }
        selected_ = partIndex;
        if (startAssemblyAnimation(exhibits, *partIndex, i, avoidOverlap)) {
            isBlocked_ = false;
            return;
        }
    }

    autoAssembling_ = false;
    isBlocked_ = hasRemaining;
    if (!hasRemaining) {
        selected_.reset();
    }
}

void PartInteraction::startDisassembly(ExhibitSet& exhibits)
{
    if (isBusy() || isGrabbing() || initialTransforms_.size() != exhibits.size()) {
        return;
    }

    assembly_.setSlots(assemblySlots());
    selected_.reset();
    candidateSlot_.reset();
    isBlocked_ = false;

    std::vector<std::size_t> everyPart(exhibits.size());
    for (std::size_t i = 0; i < everyPart.size(); ++i) {
        everyPart[i] = i;
    }
    tween_.start(movesTo(exhibits, everyPart, initialTransforms_));
}
