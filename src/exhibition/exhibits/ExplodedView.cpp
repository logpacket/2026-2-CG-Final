#include "exhibition/exhibits/ExplodedView.h"

#include "core/math/Aabb.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <map>

namespace {

constexpr float kExplodedGapMeters = 0.35f;
constexpr float kSameDirectionThreshold = 0.95f;

float projectedRadius(const Aabb& bounds, const glm::vec3& direction)
{
    return glm::dot(bounds.size() * 0.5f, glm::abs(direction));
}

float farEnd(const Aabb& bounds, const glm::vec3& direction)
{
    return glm::dot(bounds.center(), direction) + projectedRadius(bounds, direction);
}

}  // namespace

std::vector<Transform> explodedTransforms(const std::vector<SceneObject>& objects,
                                          const std::vector<PartId>& partIds, const Assembly& assembly,
                                          float amount)
{
    std::vector<Transform> transforms;
    transforms.reserve(objects.size());
    for (const SceneObject& object : objects) {
        transforms.push_back(object.transform);
    }

    amount = glm::clamp(amount, 0.0f, 1.0f);
    if (amount <= 0.0f) {
        return transforms;
    }

    std::map<PartId, std::size_t> indexById;
    std::vector<PartId> roots;
    roots.reserve(objects.size());
    std::vector<glm::vec3> directions(objects.size(), glm::vec3(0.0f));
    std::map<PartId, float> liftsByRoot;
    std::map<PartId, float> lowestByRoot;

    for (std::size_t i = 0; i < objects.size(); ++i) {
        indexById.emplace(partIds[i], i);
        roots.push_back(assembly.rootOf(partIds[i]));

        const Aabb bounds = worldBounds(objects[i]);
        if (!bounds.isEmpty()) {
            const auto lowest = lowestByRoot.try_emplace(roots.back(), bounds.min.y).first;
            lowest->second = glm::min(lowest->second, bounds.min.y);
        }
    }

    const auto boundsAt = [&](std::size_t i) {
        return objects[i].localBounds.transformed(transforms[i].matrix());
    };

    const std::vector<AssemblySlot>& slots = assembly.slots();
    for (std::size_t slotIndex = 0; slotIndex < slots.size(); ++slotIndex) {
        if (!assembly.isSlotOccupied(slotIndex)) {
            continue;
        }
        const AssemblySlot& slot = slots[slotIndex];
        const auto part = indexById.find(slot.partId);
        const auto parent = indexById.find(slot.parentId);
        if (part == indexById.end() || parent == indexById.end()) {
            continue;
        }

        const std::size_t partIndex = part->second;
        const PartId& rootId = roots[partIndex];
        const auto root = indexById.find(rootId);
        if (root == indexById.end()) {
            continue;
        }

        const glm::vec3 direction = objects[parent->second].transform.rotation * slot.explodeDirection;
        const Aabb partBounds = boundsAt(partIndex);
        const Aabb rootBounds = boundsAt(root->second);
        if (partBounds.isEmpty() || rootBounds.isEmpty()) {
            continue;
        }

        // 같은 방향으로 이미 펼친 부품보다 더 멀리 띄워야 서로 겹치지 않는다.
        float furthest = farEnd(rootBounds, direction);
        for (std::size_t j = 0; j < objects.size(); ++j) {
            if (roots[j] != rootId || glm::dot(directions[j], direction) < kSameDirectionThreshold) {
                continue;
            }
            const Aabb bounds = boundsAt(j);
            if (!bounds.isEmpty()) {
                furthest = glm::max(furthest, farEnd(bounds, direction));
            }
        }

        const float partStart =
            glm::dot(partBounds.center(), direction) - projectedRadius(partBounds, direction);
        const float distance = glm::max(kExplodedGapMeters, furthest + kExplodedGapMeters - partStart);
        transforms[partIndex].position += direction * distance;

        directions[partIndex] = direction;
        liftsByRoot.try_emplace(rootId, 0.0f);
    }

    for (std::size_t i = 0; i < objects.size(); ++i) {
        transforms[i].position = glm::mix(objects[i].transform.position, transforms[i].position, amount);
    }

    for (std::size_t i = 0; i < objects.size(); ++i) {
        const auto lift = liftsByRoot.find(roots[i]);
        const auto lowest = lowestByRoot.find(roots[i]);
        const Aabb bounds = boundsAt(i);
        if (lift != liftsByRoot.end() && lowest != lowestByRoot.end() && !bounds.isEmpty()) {
            lift->second = glm::max(lift->second, lowest->second - bounds.min.y);
        }
    }

    for (std::size_t i = 0; i < objects.size(); ++i) {
        const auto lift = liftsByRoot.find(roots[i]);
        if (lift != liftsByRoot.end()) {
            transforms[i].position.y += lift->second;
        }
    }

    return transforms;
}
