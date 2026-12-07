#include "exhibition/exhibits/ExhibitSet.h"

#include "core/geometry/Primitives.h"
#include "exhibition/exhibits/EngineAnimationMeshes.h"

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

// 주의: 한 프레임의 검사 횟수를 묶어 두므로, 멀리 끌면 남은 거리는 다음 프레임에 마저 간다.
constexpr int kMaxStepsPerMove = 32;

MeshData loadMeshOrBox(const std::string& partId, const std::string& objPath)
{
    try {
        return loadEngineExhibitMesh(partId, objPath);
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
    partIds_.reserve(specs.size());

    for (const ExhibitSpec& spec : specs) {
        const MeshData data = loadMeshOrBox(spec.id, spec.objPath);

        const Bvh& bvh = bvhs_.emplace_back(data);

        const Mesh& mesh = meshes_.emplace_back(data);

        objects_.push_back(
            {&mesh, &bvh, bvh.bounds(), spec.material, placementOf(spec, bvh.bounds(), floorHeightMeters)});

        partIds_.push_back(spec.id);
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
    const glm::vec3 offset = target - start;

    const float distance = glm::length(offset);

    const int stepCount =
        std::clamp(static_cast<int>(std::ceil(distance / kMaxStepMeters)), 1, kMaxStepsPerMove);

    const glm::vec3 step = distance > kMaxStepMeters * static_cast<float>(kMaxStepsPerMove)
                               ? offset * (kMaxStepMeters / distance)
                               : offset / static_cast<float>(stepCount);

    const auto collides = [this, index](const glm::vec3& position) { return collidesAt(index, position); };

    MoveOutcome outcome = MoveOutcome::Reached;

    for (int i = 1; i <= stepCount; ++i) {
        const MoveResult result =
            resolveMove(transform.position, start + step * static_cast<float>(i), collides);

        transform.position = result.position;
        outcome = result.outcome;

        if (outcome == MoveOutcome::Slid || outcome == MoveOutcome::Stuck) {
            break;
        }
    }

    return outcome;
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

void ExhibitSet::setTransform(std::size_t index, const Transform& transform)
{
    objects_[index].transform = transform;
}

MoveOutcome ExhibitSet::moveGroupTo(std::size_t index, const glm::vec3& target, bool avoidOverlap,
                                    const std::vector<std::size_t>& members,
                                    const std::vector<std::size_t>& ignored)
{
    const glm::vec3 start = objects_[index].transform.position;

    const glm::vec3 offset = target - start;

    if (!avoidOverlap) {
        for (const std::size_t member : members) {
            objects_[member].transform.position += offset;
        }

        return MoveOutcome::Reached;
    }

    std::vector<Transform> transforms;

    transforms.reserve(objects_.size());

    for (const SceneObject& object : objects_) {
        transforms.push_back(object.transform);
    }

    const auto collides = [this, &members, &ignored, &transforms, start](const glm::vec3& position) {
        const glm::vec3 movement = position - start;

        for (const std::size_t member : members) {
            transforms[member].position = objects_[member].transform.position + movement;
        }

        return collidesGroupAt(members, transforms, ignored);
    };

    const float distance = glm::length(offset);

    const int stepCount =
        std::clamp(static_cast<int>(std::ceil(distance / kMaxStepMeters)), 1, kMaxStepsPerMove);

    const glm::vec3 step = distance > kMaxStepMeters * static_cast<float>(kMaxStepsPerMove)
                               ? offset * (kMaxStepMeters / distance)
                               : offset / static_cast<float>(stepCount);

    glm::vec3 position = start;

    MoveOutcome outcome = MoveOutcome::Reached;

    for (int i = 1; i <= stepCount; ++i) {
        const MoveResult result = resolveMove(position, start + step * static_cast<float>(i), collides);

        position = result.position;
        outcome = result.outcome;

        if (outcome == MoveOutcome::Slid || outcome == MoveOutcome::Stuck) {
            break;
        }
    }

    // 충돌 검사로 결정된 이동량을 조립체 전체에 동일하게 적용한다.
    const glm::vec3 movement = position - start;

    for (const std::size_t member : members) {
        objects_[member].transform.position += movement;
    }

    return outcome;
}

bool ExhibitSet::canPlaceGroup(const std::vector<std::size_t>& members,
                               const std::vector<Transform>& transforms) const
{
    return !collidesGroupAt(members, transforms, {});
}

bool ExhibitSet::collidesGroupAt(const std::vector<std::size_t>& members,
                                 const std::vector<Transform>& transforms,
                                 const std::vector<std::size_t>& ignored) const
{
    for (const std::size_t member : members) {
        SceneObject candidate = objects_[member];

        candidate.transform = transforms[member];

        for (std::size_t i = 0; i < objects_.size(); ++i) {
            // 동일 조립체와 조립 후보 슬롯의 부모는 충돌 검사에서 제외한다.
            if (std::find(members.begin(), members.end(), i) != members.end() ||
                std::find(ignored.begin(), ignored.end(), i) != ignored.end()) {

                continue;
            }

            if (overlaps(candidate, objects_[i])) {
                return true;
            }
        }

        for (const SceneObject* obstacle : obstacles_) {
            if (overlaps(candidate, *obstacle)) {
                return true;
            }
        }
    }

    return false;
}

void ExhibitSet::settleGroupOnSupport(std::size_t index, const std::vector<std::size_t>& members,
                                      bool avoidOverlap)
{
    std::optional<float> movement;

    for (const std::size_t member : members) {
        const Aabb bounds = worldBounds(objects_[member]);

        if (bounds.isEmpty()) {
            continue;
        }

        const glm::vec3 center = bounds.center();

        const Ray ray{{center.x, bounds.min.y + kRestingGapMeters, center.z}, {0.0f, -1.0f, 0.0f}};

        float supportHeight = 0.0f;

        for (const SceneObject* obstacle : obstacles_) {
            if (obstacle->bvh == nullptr) {
                continue;
            }

            const Ray localRay = ray.transformed(glm::inverse(obstacle->transform.matrix()));

            const auto distance = obstacle->bvh->raycast(localRay);

            if (distance.has_value()) {
                supportHeight = std::max(supportHeight, ray.at(*distance).y);
            }
        }

        const float offset = supportHeight + kRestingGapMeters - bounds.min.y;

        if (!movement.has_value() || offset > *movement) {
            movement = offset;
        }
    }

    if (!movement.has_value() || *movement >= 0.0f) {
        return;
    }

    glm::vec3 target = objects_[index].transform.position;

    target.y += *movement;

    moveGroupTo(index, target, avoidOverlap, members, {});
}

void ExhibitSet::liftGroupForDrag(std::size_t index, const std::vector<std::size_t>& members,
                                  bool avoidOverlap)
{
    constexpr float kDragClearanceMeters = 0.25f;

    float supportTop = 0.0f;

    // 첫 번째 장애물은 전시관 전체이므로 받침대 높이 계산에서 제외한다.
    for (std::size_t i = 1; i < obstacles_.size(); ++i) {
        const Aabb bounds = worldBounds(*obstacles_[i]);

        if (!bounds.isEmpty()) {
            supportTop = std::max(supportTop, bounds.max.y);
        }
    }

    std::optional<float> lowestY;

    for (const std::size_t member : members) {
        const Aabb bounds = worldBounds(objects_[member]);

        if (!bounds.isEmpty() && (!lowestY.has_value() || bounds.min.y < *lowestY)) {

            lowestY = bounds.min.y;
        }
    }

    if (!lowestY.has_value()) {
        return;
    }

    const float lift = supportTop + kDragClearanceMeters - *lowestY;

    if (lift <= 0.0f) {
        return;
    }

    glm::vec3 target = objects_[index].transform.position;

    target.y += lift;

    moveGroupTo(index, target, avoidOverlap, members, {});
}