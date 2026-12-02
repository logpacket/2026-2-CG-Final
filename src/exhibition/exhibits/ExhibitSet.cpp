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
#include <utility>

namespace {

constexpr float kFallbackBoxMeters = 1.0f;

// 모델 파일이 없거나 깨져도 전시는 계속한다 (CODING_CONVENTION 7: 계속할 수 있는 실패).
MeshData loadMeshOrBox(const std::string& objPath)
{
    try {
        return loadObj(assetPath(objPath));
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[Exhibits] %s (drawing a box instead)\n", error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
}

Exhibit loadExhibit(const ExhibitSpec& spec)
{
    const MeshData data = loadMeshOrBox(spec.objPath);
    Bvh bvh(data);
    Transform rotated;
    rotated.rotation = glm::angleAxis(spec.yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    const Transform transform = placedOnFloor(rotated, bvh.bounds(), spec.floorPositionXZ);
    return {Mesh(data), std::move(bvh), spec.material, transform};
}

// model 행렬로 놓았을 때 부품을 감싸는 월드 AABB
Aabb worldBounds(const Exhibit& exhibit, const glm::mat4& model)
{
    return exhibit.bvh.bounds().transformed(model);
}

}  // namespace

ExhibitSet::ExhibitSet(const std::vector<ExhibitSpec>& specs)
{
    exhibits_.reserve(specs.size());
    for (const ExhibitSpec& spec : specs) {
        exhibits_.push_back(loadExhibit(spec));
    }
}

std::optional<ExhibitHit> ExhibitSet::pick(const Ray& rayWorld) const
{
    std::optional<ExhibitHit> nearest;
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const glm::mat4 model = exhibits_[i].transform.matrix();
        // 월드 AABB 에도 안 맞으면 삼각형까지 볼 필요가 없다.
        if (!raycast(rayWorld, worldBounds(exhibits_[i], model)).has_value()) {
            continue;
        }
        const std::optional<float> distance =
            exhibits_[i].bvh.raycast(rayWorld.transformed(glm::inverse(model)));
        if (distance.has_value() && (!nearest.has_value() || *distance < nearest->distance)) {
            nearest = ExhibitHit{i, *distance};
        }
    }
    return nearest;
}

MoveOutcome ExhibitSet::moveTo(std::size_t index, const glm::vec3& target, bool avoidOverlap)
{
    Transform& transform = exhibits_[index].transform;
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
    const Exhibit& moving = exhibits_[index];
    const glm::mat4 movingModel = candidate.matrix();
    const Aabb movingBounds = worldBounds(moving, movingModel);
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        if (i == index) {
            continue;
        }
        const glm::mat4 otherModel = exhibits_[i].transform.matrix();
        // 월드 AABB 가 떨어져 있으면 삼각형까지 볼 필요가 없다.
        if (!movingBounds.overlaps(worldBounds(exhibits_[i], otherModel))) {
            continue;
        }
        if (moving.bvh.overlaps(movingModel, exhibits_[i].bvh, otherModel)) {
            return true;
        }
    }
    return false;
}
