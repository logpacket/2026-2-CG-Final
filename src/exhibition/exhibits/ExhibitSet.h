// 불러온 전시 부품 전체. 부품을 받침대 위에 놓고, 광선으로 고르고, 다른 물체와 겹치지 않게 옮긴다.
#pragma once

#include "core/geometry/Bvh.h"
#include "core/math/Ray.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/MoveResolver.h"
#include "engine/scene/SceneObject.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/Exhibits.h"
#include "exhibition/room/ExhibitionRoom.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;
};

// 주의: objects_[i] 가 meshes_[i], bvhs_[i] 를 가리키므로 두 vector 에 원소를 더 넣거나 빼지 않는다.
//       같은 이유로 복사하지 않는다. room 은 이 ExhibitSet 보다 오래 살아 있어야 한다 (전시관 물체를 빌려 쓴다).
class ExhibitSet {
public:
    ExhibitSet(const std::vector<ExhibitSpec>& specs, const ExhibitionRoom& room);

    ExhibitSet(const ExhibitSet&) = delete;
    ExhibitSet& operator=(const ExhibitSet&) = delete;
    ExhibitSet(ExhibitSet&&) = delete;
    ExhibitSet& operator=(ExhibitSet&&) = delete;
    ~ExhibitSet() = default;

    std::size_t size() const { return objects_.size(); }
    const SceneObject& operator[](std::size_t index) const { return objects_[index]; }
    const std::vector<SceneObject>& objects() const { return objects_; }
    const std::vector<std::string>& ids() const { return partIds_; }

    std::optional<ExhibitHit> pick(const Ray& rayWorld) const;
    MoveOutcome moveTo(std::size_t index, const glm::vec3& target, bool avoidOverlap);

    MoveOutcome moveGroupTo(std::size_t index, const glm::vec3& target, bool avoidOverlap,
                            const std::vector<std::size_t>& members, const std::vector<std::size_t>& ignored);

    bool canPlaceGroup(const std::vector<std::size_t>& members,
                       const std::vector<Transform>& transforms) const;

    const std::string& id(std::size_t index) const { return partIds_[index]; }
    void setTransform(std::size_t index, const Transform& transform);

    void liftGroupForDrag(std::size_t index, const std::vector<std::size_t>& members, bool avoidOverlap);

    void settleGroupOnSupport(std::size_t index, const std::vector<std::size_t>& members, bool avoidOverlap);

private:
    bool collidesAt(std::size_t index, const glm::vec3& position) const;

    bool collidesGroupAt(const std::vector<std::size_t>& members, const std::vector<Transform>& transforms,
                         const std::vector<std::size_t>& ignored) const;

    std::vector<Mesh> meshes_;
    std::vector<Bvh> bvhs_;
    std::vector<SceneObject> objects_;
    std::vector<const SceneObject*> obstacles_;
    float dragLiftTopMeters_ = 0.0f;  // 끄는 부품의 바닥을 이 높이(가장 높은 받침대 윗면)보다 위로 올린다
    std::vector<std::string> partIds_;
};