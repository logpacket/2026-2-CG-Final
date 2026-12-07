#include "exhibition/exhibits/AssemblyPlacement.h"

#include "core/math/Aabb.h"

#include <glm/common.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <map>

namespace {

std::map<PartId, Transform> transformsById(const ExhibitSet& exhibits)
{
    std::map<PartId, Transform> transforms;
    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        transforms.emplace(exhibits.id(i), exhibits[i].transform);
    }
    return transforms;
}

std::map<PartId, Aabb> localBoundsById(const ExhibitSet& exhibits)
{
    std::map<PartId, Aabb> bounds;
    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        bounds.emplace(exhibits.id(i), exhibits[i].localBounds);
    }
    return bounds;
}

std::optional<float> lowestY(const ExhibitSet& exhibits, const std::vector<std::size_t>& indices)
{
    std::optional<float> lowest;
    for (const std::size_t index : indices) {
        const Aabb bounds = worldBounds(exhibits[index]);
        if (!bounds.isEmpty() && (!lowest.has_value() || bounds.min.y < *lowest)) {
            lowest = bounds.min.y;
        }
    }
    return lowest;
}

}  // namespace

std::vector<std::size_t> assemblyGroupIndices(const ExhibitSet& exhibits, const Assembly& assembly,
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

std::optional<std::size_t> findAssemblySlot(const ExhibitSet& exhibits, const Assembly& assembly,
                                            std::size_t partIndex, const Ray& cursorRay)
{
    const PartId& partId = exhibits.id(partIndex);
    const std::map<PartId, Transform> transforms = transformsById(exhibits);
    const std::map<PartId, Aabb> localBounds = localBoundsById(exhibits);

    const auto candidateAtHeight = [&](float y) -> std::optional<std::size_t> {
        const std::optional<float> distance = raycastHorizontalPlane(cursorRay, y);
        if (!distance.has_value()) {
            return std::nullopt;
        }
        const glm::vec3 cursor = cursorRay.at(*distance);
        return assembly.findCandidateSlot(partId, glm::vec2(cursor.x, cursor.z), transforms, localBounds);
    };

    if (const std::optional<std::size_t> onFloor = candidateAtHeight(0.0f)) {
        return onFloor;
    }

    // 받침대 위에 놓인 부모 부품에도 붙일 수 있도록 부모 부품 높이의 평면에서 다시 찾는다.
    const std::vector<AssemblySlot>& slots = assembly.slots();
    for (std::size_t i = 0; i < slots.size(); ++i) {
        const AssemblySlot& slot = slots[i];
        if (slot.partId != partId || assembly.isSlotOccupied(i)) {
            continue;
        }
        const std::optional<Transform> parentTransform = assembly.worldTransform(slot.parentId, transforms);
        const auto parentBounds = localBounds.find(slot.parentId);
        if (!parentTransform.has_value() || parentBounds == localBounds.end() ||
            parentBounds->second.isEmpty()) {
            continue;
        }
        const Aabb bounds = parentBounds->second.transformed(parentTransform->matrix());
        if (const std::optional<std::size_t> onParent = candidateAtHeight(bounds.center().y)) {
            return onParent;
        }
    }
    return std::nullopt;
}

std::optional<std::vector<Transform>> assembledTransforms(const ExhibitSet& exhibits,
                                                          const Assembly& assembly, std::size_t partIndex,
                                                          std::size_t slotIndex)
{
    const PartId& partId = exhibits.id(partIndex);
    Assembly attached = assembly;
    if (!attached.attach(partId, slotIndex)) {
        return std::nullopt;
    }

    const std::optional<float> previousLowestY =
        lowestY(exhibits, assemblyGroupIndices(exhibits, assembly, assembly.slots()[slotIndex].parentId));
    const std::map<PartId, Transform> transforms = transformsById(exhibits);
    const PartId root = attached.rootOf(partId);

    std::vector<Transform> targets;
    targets.reserve(exhibits.size());
    std::optional<float> newLowestY;
    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        targets.push_back(exhibits[i].transform);
        if (attached.rootOf(exhibits.id(i)) != root) {
            continue;
        }
        const std::optional<Transform> transform = attached.worldTransform(exhibits.id(i), transforms);
        if (!transform.has_value()) {
            return std::nullopt;
        }
        targets[i] = *transform;
        const Aabb bounds = exhibits[i].localBounds.transformed(targets[i].matrix());
        if (!bounds.isEmpty() && (!newLowestY.has_value() || bounds.min.y < *newLowestY)) {
            newLowestY = bounds.min.y;
        }
    }

    if (previousLowestY.has_value() && newLowestY.has_value()) {
        const float lift = glm::max(0.0f, *previousLowestY - *newLowestY);
        for (std::size_t i = 0; i < exhibits.size(); ++i) {
            if (attached.rootOf(exhibits.id(i)) == root) {
                targets[i].position.y += lift;
            }
        }
    }
    return targets;
}
