#include "exhibition/exhibits/ExhibitSet.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

constexpr float kFallbackBoxMeters = 1.0f;
// 주의: 맞닿은 면도 겹침으로 보므로, 받침대에 딱 붙여 놓으면 처음부터 받침대와 겹친 상태가 된다.
constexpr float kRestingGapMeters = 0.01f;
// 주의: 겹침은 표면끼리 만나는지로만 판단하므로, 한 번에 멀리 옮기면 물체 안쪽으로 건너뛸 수 있다.
constexpr float kMaxStepMeters = 0.25f;

MeshData loadMeshOrBox(const std::string& objPath)
{
    try {
        return loadObj(assetPath(objPath));
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[Exhibits] %s (drawing a box instead)\n", error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
}

Transform placementOf(const ExhibitSpec& spec, const Aabb& localBounds, float floorHeightMeters)
{
    Transform rotated;
    rotated.rotation = glm::angleAxis(spec.yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    Transform placed = placedOnFloor(rotated, localBounds, spec.floorPositionXZ);
    placed.position.y += floorHeightMeters + kRestingGapMeters;
    return placed;
}

}  // namespace

ExhibitSet::ExhibitSet(const std::vector<ExhibitSpec>& specs, float floorHeightMeters,
                       std::vector<const SceneObject*> obstacles)
    : obstacles_(std::move(obstacles))
{
    meshes_.reserve(specs.size());
    bvhs_.reserve(specs.size());
    objects_.reserve(specs.size());
    for (const ExhibitSpec& spec : specs) {
        const MeshData data = loadMeshOrBox(spec.objPath);
        const Bvh& bvh = bvhs_.emplace_back(data);
        const Mesh& mesh = meshes_.emplace_back(data);
        objects_.push_back(
            {&mesh, &bvh, bvh.bounds(), spec.material, placementOf(spec, bvh.bounds(), floorHeightMeters)});
    }
}

std::optional<ExhibitHit> ExhibitSet::pick(const Ray& rayWorld) const
{
    std::optional<ExhibitHit> nearest;
    for (std::size_t i = 0; i < objects_.size(); ++i) {
        if (!raycast(rayWorld, worldBounds(objects_[i])).has_value()) {
            continue;
        }
        const glm::mat4 modelFromWorld = glm::inverse(objects_[i].transform.matrix());
        const std::optional<float> distance = bvhs_[i].raycast(rayWorld.transformed(modelFromWorld));
        if (distance.has_value() && (!nearest.has_value() || *distance < nearest->distance)) {
            nearest = ExhibitHit{i, *distance};
        }
    }
    return nearest;
}

MoveOutcome ExhibitSet::moveTo(std::size_t index, const glm::vec3& target, bool avoidOverlap)
{
    Transform& transform = objects_[index].transform;
    if (!avoidOverlap) {
        transform.position = target;
        return MoveOutcome::Reached;
    }
    const glm::vec3 start = transform.position;
    const int stepCount =
        std::max(1, static_cast<int>(std::ceil(glm::distance(start, target) / kMaxStepMeters)));
    const auto collides = [this, index](const glm::vec3& position) { return collidesAt(index, position); };
    for (int step = 1; step <= stepCount; ++step) {
        const glm::vec3 next =
            glm::mix(start, target, static_cast<float>(step) / static_cast<float>(stepCount));
        const MoveResult result = resolveMove(transform.position, next, collides);
        transform.position = result.position;
        if (result.outcome != MoveOutcome::Reached) {
            return result.outcome;
        }
    }
    return MoveOutcome::Reached;
}

bool ExhibitSet::collidesAt(std::size_t index, const glm::vec3& position) const
{
    SceneObject candidate = objects_[index];
    candidate.transform.position = position;
    for (std::size_t i = 0; i < objects_.size(); ++i) {
        if (i != index && overlaps(candidate, objects_[i])) {
            return true;
        }
    }
    for (const SceneObject* obstacle : obstacles_) {
        if (overlaps(candidate, *obstacle)) {
            return true;
        }
    }
    return false;
}
