#include "exhibition/exhibits/ExhibitSet.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>

namespace {

constexpr float kFallbackBoxMeters = 1.0f;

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
    placed.position.y += floorHeightMeters;
    return placed;
}

Aabb worldBounds(const SceneObject& object, const glm::mat4& model)
{
    return object.localBounds.transformed(model);
}

}  // namespace

ExhibitSet::ExhibitSet(const std::vector<ExhibitSpec>& specs, float floorHeightMeters)
{
    meshes_.reserve(specs.size());
    bvhs_.reserve(specs.size());
    objects_.reserve(specs.size());
    for (const ExhibitSpec& spec : specs) {
        const MeshData data = loadMeshOrBox(spec.objPath);
        const Bvh& bvh = bvhs_.emplace_back(data);
        const Mesh& mesh = meshes_.emplace_back(data);
        objects_.push_back(
            {&mesh, bvh.bounds(), spec.material, placementOf(spec, bvh.bounds(), floorHeightMeters)});
    }
}

std::optional<ExhibitHit> ExhibitSet::pick(const Ray& rayWorld) const
{
    std::optional<ExhibitHit> nearest;
    for (std::size_t i = 0; i < objects_.size(); ++i) {
        const glm::mat4 model = objects_[i].transform.matrix();
        if (!raycast(rayWorld, worldBounds(objects_[i], model)).has_value()) {
            continue;
        }
        const std::optional<float> distance = bvhs_[i].raycast(rayWorld.transformed(glm::inverse(model)));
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
    const MoveResult result =
        resolveMove(transform.position, target, [this, index, &transform](const glm::vec3& position) {
            Transform candidate = transform;
            candidate.position = position;
            return collidesWithOthers(index, candidate);
        });
    transform.position = result.position;
    return result.outcome;
}

bool ExhibitSet::collidesWithOthers(std::size_t index, const Transform& candidate) const
{
    const glm::mat4 movingModel = candidate.matrix();
    const Aabb movingBounds = worldBounds(objects_[index], movingModel);
    for (std::size_t i = 0; i < objects_.size(); ++i) {
        if (i == index) {
            continue;
        }
        const glm::mat4 otherModel = objects_[i].transform.matrix();
        if (!movingBounds.overlaps(worldBounds(objects_[i], otherModel))) {
            continue;
        }
        if (bvhs_[index].overlaps(movingModel, bvhs_[i], otherModel)) {
            return true;
        }
    }
    return false;
}
