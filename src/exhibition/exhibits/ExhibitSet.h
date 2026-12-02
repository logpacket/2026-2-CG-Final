// 불러온 전시 부품 전체. 부품을 바닥에 놓고, 광선으로 고르고, 서로 겹치지 않게 옮긴다.
#pragma once

#include "core/geometry/Bvh.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/MoveResolver.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/Exhibits.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>
#include <vector>

struct Exhibit {
    Mesh mesh;
    Bvh bvh;
    Material material;
    Transform transform;
};

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;
};

class ExhibitSet {
public:
    explicit ExhibitSet(const std::vector<ExhibitSpec>& specs);

    std::size_t size() const { return exhibits_.size(); }
    const Exhibit& operator[](std::size_t index) const { return exhibits_[index]; }

    std::optional<ExhibitHit> pick(const Ray& rayWorld) const;

    MoveOutcome moveTo(std::size_t index, const glm::vec3& target, bool avoidOverlap);

private:
    bool collidesWithOthers(std::size_t index, const Transform& candidate) const;

    std::vector<Exhibit> exhibits_;
};
