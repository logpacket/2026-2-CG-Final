#include "exhibition/exhibits/PartInteraction.h"

#include "exhibition/exhibits/AssemblySlots.h"
#include "exhibition/exhibits/PartIds.h"
#include "exhibition/room/ExhibitionRoom.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <map>
#include <optional>
#include <vector>

namespace {

constexpr float kAssemblyDurationSeconds = 0.3f;

std::map<PartId, Transform> collectTransforms(const ExhibitSet& exhibits)
{
    std::map<PartId, Transform> transforms;

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        transforms.emplace(exhibits.id(i), exhibits[i].transform);
    }

    return transforms;
}

std::vector<std::size_t> assemblyIndices(const ExhibitSet& exhibits, const Assembly& assembly,
                                         const PartId& partId)
{
    std::vector<std::size_t> indices;
    const PartId root = assembly.rootOf(partId);

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        if (assembly.rootOf(exhibits.id(i)) == root) {
            indices.push_back(i);
        }
    }

    return indices;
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
    return assemblyIndices(exhibits, assembly_, exhibits.id(*selected_));
}

void PartInteraction::update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits,
                             bool avoidOverlap, float deltaSeconds)
{
    if (!assemblyAnimations_.empty()) {
        updateAssemblyAnimation(exhibits, deltaSeconds);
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
        isBlocked_ = false;

        if (dragger_.isGrabbing() && selected_.has_value()) {
            candidateSlot_ = findAssemblyCandidate(cursorRay, exhibits);

            if (candidateSlot_.has_value()) {
                isBlocked_ = !startAssemblyAnimation(exhibits, avoidOverlap);
            } else {
                const std::size_t index = *selected_;
                const auto members = assemblyIndices(exhibits, assembly_, exhibits.id(index));

                exhibits.settleGroupOnSupport(index, members, avoidOverlap);
            }
        }

        dragger_.release();
        candidateSlot_.reset();
    }

    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return;
    }

    const std::optional<glm::vec3> target = dragger_.dragTo(cursorRay);

    if (!target.has_value()) {
        candidateSlot_.reset();
        return;
    }

    const std::size_t index = *selected_;

    candidateSlot_ = findAssemblyCandidate(cursorRay, exhibits);

    const auto members = assemblyIndices(exhibits, assembly_, exhibits.id(index));

    std::vector<std::size_t> ignored;

    if (candidateSlot_.has_value()) {
        const AssemblySlot& slot = assembly_.slots()[*candidateSlot_];

        for (std::size_t i = 0; i < exhibits.size(); ++i) {
            if (exhibits.id(i) == slot.parentId) {
                ignored.push_back(i);
                break;
            }
        }
    }

    const glm::vec3 clampedTarget = clampToRoomFloor(*target);

    const MoveOutcome outcome =
        members.size() == 1 && ignored.empty()
            ? exhibits.moveTo(index, clampedTarget, avoidOverlap)
            : exhibits.moveGroupTo(index, clampedTarget, avoidOverlap, members, ignored);

    isBlocked_ = outcome != MoveOutcome::Reached;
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

    const auto members = assemblyIndices(exhibits, assembly_, exhibits.id(hit->index));

    exhibits.liftGroupForDrag(hit->index, members, avoidOverlap);

    dragger_.grab(cursorRay.at(hit->distance), exhibits[hit->index].transform.position);
}

std::optional<std::size_t> PartInteraction::findAssemblyCandidate(const Ray& cursorRay,
                                                                  const ExhibitSet& exhibits) const
{
    if (!selected_.has_value()) {
        return std::nullopt;
    }

    const PartId& partId = exhibits.id(*selected_);
    const auto transforms = collectTransforms(exhibits);

    std::map<PartId, Aabb> localBounds;

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        localBounds.emplace(exhibits.id(i), exhibits[i].localBounds);
    }

    const auto distance = raycastHorizontalPlane(cursorRay, 0.0f);

    if (distance.has_value()) {
        const glm::vec3 cursor = cursorRay.at(*distance);

        const auto candidate =
            assembly_.findCandidateSlot(partId, glm::vec2(cursor.x, cursor.z), transforms, localBounds);

        if (candidate.has_value()) {
            return candidate;
        }
    }

    // 받침대 위의 부품도 선택할 수 있도록 부모 부품 높이에서 후보를 다시 검사한다.
    const auto& slots = assembly_.slots();

    for (std::size_t i = 0; i < slots.size(); ++i) {
        const AssemblySlot& slot = slots[i];

        if (slot.partId != partId || assembly_.isSlotOccupied(i)) {
            continue;
        }

        const auto parentTransform = assembly_.worldTransform(slot.parentId, transforms);
        const auto parentBounds = localBounds.find(slot.parentId);

        if (!parentTransform.has_value() || parentBounds == localBounds.end() ||
            parentBounds->second.isEmpty()) {
            continue;
        }

        const Aabb bounds = parentBounds->second.transformed(parentTransform->matrix());

        const auto parentDistance = raycastHorizontalPlane(cursorRay, bounds.center().y);

        if (!parentDistance.has_value()) {
            continue;
        }

        const glm::vec3 cursor = cursorRay.at(*parentDistance);

        const auto candidate =
            assembly_.findCandidateSlot(partId, glm::vec2(cursor.x, cursor.z), transforms, localBounds);

        if (candidate.has_value()) {
            return candidate;
        }
    }

    return std::nullopt;
}

std::optional<std::vector<Transform>>
PartInteraction::assemblyTargetTransforms(const ExhibitSet& exhibits) const
{
    if (!selected_.has_value() || !candidateSlot_.has_value()) {
        return std::nullopt;
    }

    const PartId& partId = exhibits.id(*selected_);
    const AssemblySlot& slot = assembly_.slots()[*candidateSlot_];

    const auto transforms = collectTransforms(exhibits);

    Assembly previewAssembly = assembly_;

    if (!previewAssembly.attach(partId, *candidateSlot_)) {
        return std::nullopt;
    }

    const auto parentMembers = assemblyIndices(exhibits, assembly_, slot.parentId);

    std::optional<float> previousLowestY;

    for (const std::size_t index : parentMembers) {
        const Aabb bounds = worldBounds(exhibits[index]);

        if (!bounds.isEmpty() && (!previousLowestY.has_value() || bounds.min.y < *previousLowestY)) {
            previousLowestY = bounds.min.y;
        }
    }

    const PartId root = previewAssembly.rootOf(partId);

    std::vector<Transform> targets;
    targets.reserve(exhibits.size());

    std::optional<float> lowestY;

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        targets.push_back(exhibits[i].transform);

        if (previewAssembly.rootOf(exhibits.id(i)) != root) {
            continue;
        }

        const auto transform = previewAssembly.worldTransform(exhibits.id(i), transforms);

        if (!transform.has_value()) {
            return std::nullopt;
        }

        targets[i] = *transform;

        const Aabb bounds = exhibits[i].localBounds.transformed(targets[i].matrix());

        if (!bounds.isEmpty() && (!lowestY.has_value() || bounds.min.y < *lowestY)) {
            lowestY = bounds.min.y;
        }
    }

    // 조립체의 기존 받침 높이보다 아래로 내려가지 않도록 보정한다.
    if (previousLowestY.has_value() && lowestY.has_value()) {
        const float lift = glm::max(0.0f, *previousLowestY - *lowestY);

        for (std::size_t i = 0; i < exhibits.size(); ++i) {
            if (previewAssembly.rootOf(exhibits.id(i)) == root) {
                targets[i].position.y += lift;
            }
        }
    }

    return targets;
}

bool PartInteraction::startAssemblyAnimation(ExhibitSet& exhibits, bool avoidOverlap)
{
    if (!selected_.has_value() || !candidateSlot_.has_value()) {
        return false;
    }

    const auto targets = assemblyTargetTransforms(exhibits);

    if (!targets.has_value()) {
        return false;
    }

    const PartId& partId = exhibits.id(*selected_);

    Assembly nextAssembly = assembly_;

    if (!nextAssembly.attach(partId, *candidateSlot_)) {
        return false;
    }

    const auto members = assemblyIndices(exhibits, nextAssembly, partId);

    if (avoidOverlap && !exhibits.canPlaceGroup(members, *targets)) {
        return false;
    }

    assembly_ = nextAssembly;

    assemblyAnimations_.clear();
    assemblyElapsedSeconds_ = 0.0f;

    for (const std::size_t index : members) {
        assemblyAnimations_.push_back(AssemblyAnimation{index, exhibits[index].transform, (*targets)[index]});
    }

    return true;
}

void PartInteraction::updateAssemblyAnimation(ExhibitSet& exhibits, float deltaSeconds)
{
    assemblyElapsedSeconds_ += deltaSeconds;

    const float progress = glm::clamp(assemblyElapsedSeconds_ / kAssemblyDurationSeconds, 0.0f, 1.0f);

    const float t = glm::smoothstep(0.0f, 1.0f, progress);

    for (const AssemblyAnimation& animation : assemblyAnimations_) {
        if (progress >= 1.0f) {
            exhibits.setTransform(animation.exhibitIndex, animation.target);
            continue;
        }

        Transform transform;

        transform.position = glm::mix(animation.start.position, animation.target.position, t);

        transform.rotation = glm::slerp(animation.start.rotation, animation.target.rotation, t);

        transform.scale = glm::mix(animation.start.scale, animation.target.scale, t);

        exhibits.setTransform(animation.exhibitIndex, transform);
    }

    if (progress >= 1.0f) {
        assemblyAnimations_.clear();
        assemblyElapsedSeconds_ = 0.0f;
    }
}

std::optional<Transform> PartInteraction::previewTransform(const ExhibitSet& exhibits) const
{
    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return std::nullopt;
    }

    const auto targets = assemblyTargetTransforms(exhibits);

    if (!targets.has_value()) {
        return std::nullopt;
    }

    return (*targets)[*selected_];
}

void PartInteraction::rememberInitialTransforms(const ExhibitSet& exhibits)
{
    initialTransforms_.clear();
    initialTransforms_.reserve(exhibits.size());

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        initialTransforms_.push_back(exhibits[i].transform);
    }
}

void PartInteraction::startAutoAssembly(ExhibitSet& exhibits, const Aabb& standBounds, bool avoidOverlap)
{
    if (isBusy() || isGrabbing() || standBounds.isEmpty()) {
        return;
    }

    selected_.reset();
    candidateSlot_.reset();
    isBlocked_ = false;

    std::optional<std::size_t> rootIndex;

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        if (exhibits.id(i) == kCylinderBlockId) {
            rootIndex = i;
            break;
        }
    }

    if (!rootIndex.has_value()) {
        return;
    }

    const auto members = assemblyIndices(exhibits, assembly_, exhibits.id(*rootIndex));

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

    constexpr float kStandGapMeters = 0.01f;

    const glm::vec3 offset{standBounds.center().x - rootBounds.center().x,
                           standBounds.max.y + kStandGapMeters - lowestY,
                           standBounds.center().z - rootBounds.center().z};

    std::vector<Transform> targets;
    targets.reserve(exhibits.size());

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        targets.push_back(exhibits[i].transform);
    }

    for (const std::size_t index : members) {
        targets[index].position += offset;
    }

    if (avoidOverlap && !exhibits.canPlaceGroup(members, targets)) {
        selected_ = rootIndex;
        isBlocked_ = true;
        return;
    }

    assemblyAnimations_.clear();
    assemblyElapsedSeconds_ = 0.0f;

    // 실린더 블록과 기존 조립체를 중앙 받침대로 먼저 이동한다.
    for (const std::size_t index : members) {
        assemblyAnimations_.push_back(AssemblyAnimation{index, exhibits[index].transform, targets[index]});
    }

    autoAssembling_ = true;
}

void PartInteraction::updateAutoAssembly(ExhibitSet& exhibits, bool avoidOverlap)
{
    const auto& slots = assembly_.slots();
    bool hasRemaining = false;

    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (assembly_.isSlotOccupied(i)) {
            continue;
        }

        hasRemaining = true;

        for (std::size_t j = 0; j < exhibits.size(); ++j) {
            if (exhibits.id(j) != slots[i].partId) {
                continue;
            }

            selected_ = j;
            candidateSlot_ = i;

            const bool started = startAssemblyAnimation(exhibits, avoidOverlap);

            candidateSlot_.reset();

            if (started) {
                isBlocked_ = false;
                return;
            }

            break;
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

    assemblyAnimations_.clear();
    assemblyAnimations_.reserve(exhibits.size());
    assemblyElapsedSeconds_ = 0.0f;

    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        assemblyAnimations_.push_back(AssemblyAnimation{i, exhibits[i].transform, initialTransforms_[i]});
    }
}
