#include "engine/interaction/CameraCollision.h"

#include "core/geometry/Bvh.h"
#include "core/math/Aabb.h"
#include "core/math/Triangle.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace {

// 주의: 한 번에 몸 반지름보다 멀리 움직이면 얇은 벽을 건너뛴다.
constexpr float kStepPerRadius = 0.5f;
constexpr int kMaxSteps = 64;
constexpr int kMaxPushIterations = 4;
constexpr float kMinHorizontalPush = 0.3f;
constexpr float kSkinMeters = 1e-3f;
constexpr float kBehindFaceToleranceMeters = 1e-4f;
constexpr float kMinNormalLengthSquared = 1e-12f;
constexpr float kMinDistanceMeters = 1e-6f;
constexpr float kGatherMarginMeters = 1.0f;

struct PlacedObstacle {
    const Bvh* bvh = nullptr;
    glm::mat4 worldFromModel{1.0f};
    glm::mat4 modelFromWorld{1.0f};
    Aabb boundsWorld;
};

struct BodyContact {
    glm::vec3 pushDirection{0.0f};
    float pushMeters = 0.0f;
};

struct SettledBody {
    glm::vec3 eye{0.0f};
    float penetrationMeters = 0.0f;
};

Aabb grown(Aabb box, float meters)
{
    box.min -= glm::vec3(meters);
    box.max += glm::vec3(meters);
    return box;
}

bool contains(const Aabb& outer, const Aabb& inner)
{
    return !outer.isEmpty() && outer.min.x <= inner.min.x && outer.min.y <= inner.min.y &&
           outer.min.z <= inner.min.z && inner.max.x <= outer.max.x && inner.max.y <= outer.max.y &&
           inner.max.z <= outer.max.z;
}

Aabb boundsOf(const Triangle& triangle)
{
    Aabb box;
    box.expand(triangle.a);
    box.expand(triangle.b);
    box.expand(triangle.c);
    return box;
}

std::optional<BodyContact> contactWith(const Capsule& body, const Triangle& triangle)
{
    const glm::vec3 normal = glm::cross(triangle.b - triangle.a, triangle.c - triangle.a);
    const float normalLengthSquared = glm::dot(normal, normal);
    if (normalLengthSquared < kMinNormalLengthSquared) {
        return std::nullopt;
    }
    const glm::vec3 faceNormal = normal / std::sqrt(normalLengthSquared);
    const SegmentTriangleClosest closest = closestPoints(body.base, body.tip, triangle);
    if (glm::dot(closest.onSegment - triangle.a, faceNormal) < -kBehindFaceToleranceMeters) {
        return std::nullopt;
    }
    const glm::vec3 away = closest.onSegment - closest.onTriangle;
    const float distance = glm::length(away);
    if (distance >= body.radius) {
        return std::nullopt;
    }
    const glm::vec3 direction = distance > kMinDistanceMeters ? away / distance : faceNormal;
    const glm::vec2 horizontal(direction.x, direction.z);
    const float horizontalLength = glm::length(horizontal);
    if (horizontalLength < kMinHorizontalPush) {
        return std::nullopt;
    }
    return BodyContact{glm::vec3(horizontal.x, 0.0f, horizontal.y) / horizontalLength,
                       (body.radius - distance) / horizontalLength};
}

class NearbySurfaces {
public:
    explicit NearbySurfaces(const std::vector<const SceneObject*>& obstacles)
    {
        obstacles_.reserve(obstacles.size());
        for (const SceneObject* obstacle : obstacles) {
            if (obstacle->bvh == nullptr || obstacle->bvh->empty()) {
                continue;
            }
            const glm::mat4 matrix = obstacle->transform.matrix();
            obstacles_.push_back({obstacle->bvh, matrix, glm::inverse(matrix), worldBounds(*obstacle)});
        }
    }

    bool empty() const { return obstacles_.empty(); }

    void gather(const Aabb& regionWorld)
    {
        region_ = regionWorld;
        triangles_.clear();
        bounds_.clear();
        for (const PlacedObstacle& obstacle : obstacles_) {
            if (!obstacle.boundsWorld.overlaps(regionWorld)) {
                continue;
            }
            for (const Triangle& triangleModel :
                 obstacle.bvh->trianglesNear(regionWorld.transformed(obstacle.modelFromWorld))) {
                triangles_.push_back(triangleModel.transformed(obstacle.worldFromModel));
                bounds_.push_back(boundsOf(triangles_.back()));
            }
        }
    }

    std::optional<BodyContact> deepestContact(const Capsule& body)
    {
        const Aabb bodyBounds = body.bounds();
        if (!contains(region_, bodyBounds)) {
            gather(grown(bodyBounds, kGatherMarginMeters));
        }
        std::optional<BodyContact> deepest;
        for (std::size_t i = 0; i < triangles_.size(); ++i) {
            if (!bounds_[i].overlaps(bodyBounds)) {
                continue;
            }
            const std::optional<BodyContact> contact = contactWith(body, triangles_[i]);
            if (contact.has_value() && (!deepest.has_value() || contact->pushMeters > deepest->pushMeters)) {
                deepest = contact;
            }
        }
        return deepest;
    }

private:
    std::vector<PlacedObstacle> obstacles_;
    Aabb region_;
    std::vector<Triangle> triangles_;
    std::vector<Aabb> bounds_;
};

SettledBody settled(glm::vec3 eye, const CameraBody& body, NearbySurfaces& surfaces,
                    const CircleColliders& circles)
{
    for (int i = 0;; ++i) {
        const glm::vec2 outsideCircles = pushOut(glm::vec2(eye.x, eye.z), body.radiusMeters, circles);
        eye = glm::vec3(outsideCircles.x, eye.y, outsideCircles.y);
        const std::optional<BodyContact> contact = surfaces.deepestContact(cameraBodyAt(eye, body));
        if (!contact.has_value()) {
            return {eye, 0.0f};
        }
        if (i == kMaxPushIterations) {
            return {eye, contact->pushMeters};
        }
        eye += contact->pushDirection * (contact->pushMeters + kSkinMeters);
    }
}

}  // namespace

Capsule cameraBodyAt(const glm::vec3& eye, const CameraBody& body)
{
    const float baseY = std::min(body.footClearanceMeters + body.radiusMeters, eye.y);
    return {glm::vec3(eye.x, baseY, eye.z), eye, body.radiusMeters};
}

glm::vec3 moveCameraBody(const glm::vec3& from, const glm::vec3& to, const CameraBody& body,
                         const std::vector<const SceneObject*>& obstacles, const CircleColliders& circles)
{
    const glm::vec3 offset(to.x - from.x, 0.0f, to.z - from.z);
    const float distance = glm::length(offset);
    NearbySurfaces surfaces(obstacles);
    if (distance <= 0.0f || (surfaces.empty() && circles.obstacles.empty() &&
                             circles.boundary.radius == std::numeric_limits<float>::max())) {
        return from + offset;
    }

    const float maxStep = body.radiusMeters * kStepPerRadius;
    const int stepCount = std::clamp(static_cast<int>(std::ceil(distance / maxStep)), 1, kMaxSteps);
    const glm::vec3 step = distance > maxStep * static_cast<float>(kMaxSteps)
                               ? offset * (maxStep / distance)
                               : offset / static_cast<float>(stepCount);

    Aabb sweptBounds = cameraBodyAt(from, body).bounds();
    const Aabb endBounds = cameraBodyAt(from + step * static_cast<float>(stepCount), body).bounds();
    sweptBounds.expand(endBounds.min);
    sweptBounds.expand(endBounds.max);
    surfaces.gather(grown(sweptBounds, kGatherMarginMeters));

    const std::optional<BodyContact> startContact = surfaces.deepestContact(cameraBodyAt(from, body));
    SettledBody current{from, startContact.has_value() ? startContact->pushMeters : 0.0f};
    for (int i = 0; i < stepCount; ++i) {
        const SettledBody next = settled(current.eye + step, body, surfaces, circles);
        if (next.penetrationMeters > current.penetrationMeters + kSkinMeters) {
            break;
        }
        current = next;
    }
    return current.eye;
}
