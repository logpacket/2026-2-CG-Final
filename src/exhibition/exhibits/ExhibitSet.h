// 불러온 전시 부품 전체. 부품을 받침대 위에 놓고, 광선으로 고르고, 다른 물체와 겹치지 않게 옮기고, 떨어뜨리고 민다.
#pragma once

#include "core/geometry/Bvh.h"
#include "core/math/Aabb.h"
#include "core/math/Ray.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/MoveResolver.h"
#include "engine/physics/Motion.h"
#include "engine/scene/SceneObject.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/Exhibits.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>
#include <vector>

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;
};

// 주의: objects_[i] 가 meshes_[i], bvhs_[i] 를 가리키므로 두 vector 에 원소를 더 넣거나 빼지 않는다.
//       obstacles 는 이 ExhibitSet 보다 오래 살아 있어야 한다.
class ExhibitSet {
public:
    ExhibitSet(const std::vector<ExhibitSpec>& specs, float floorHeightMeters,
               std::vector<const SceneObject*> obstacles);

    std::size_t size() const { return objects_.size(); }
    const SceneObject& operator[](std::size_t index) const { return objects_[index]; }

    float massKg(std::size_t index) const { return massesKg_[index]; }

    std::optional<ExhibitHit> pick(const Ray& rayWorld) const;

    MoveOutcome moveTo(std::size_t index, const glm::vec3& target, bool avoidOverlap);
    void drop(std::size_t index);
    void simulate(float deltaSeconds, std::optional<std::size_t> held);

private:
    bool collidesAt(std::size_t index, const glm::vec3& position, std::optional<std::size_t> ignored) const;
    void pushAside(std::size_t pusher, const glm::vec3& pusherTarget, const glm::vec3& pusherVelocity);
    void wakePartsTouching(const Aabb& area, std::size_t except);
    bool canCollide(std::size_t first, std::size_t second) const;
    bool followsPhysics(std::size_t index) const;

    std::vector<Mesh> meshes_;
    std::vector<Bvh> bvhs_;
    std::vector<SceneObject> objects_;
    std::vector<const SceneObject*> obstacles_;
    std::vector<Motion> motions_;
    std::vector<float> massesKg_;
    float lastDeltaSeconds_ = 0.0f;
};
