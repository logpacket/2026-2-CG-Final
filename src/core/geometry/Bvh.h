// 삼각형 메시의 경계 볼륨 계층(BVH). 광선 검사와 메시끼리의 겹침 검사가 모든 삼각형 대신 일부만 보게 한다.
#pragma once

#include "core/geometry/MeshData.h"
#include "core/math/Aabb.h"
#include "core/math/Ray.h"
#include "core/math/Triangle.h"

#include <glm/mat4x4.hpp>

#include <cstdint>
#include <optional>
#include <vector>

struct BvhNode {
    Aabb bounds;
    std::uint32_t firstChild = 0;
    std::uint32_t firstTriangle = 0;
    std::uint32_t triangleCount = 0;

    bool isLeaf() const { return triangleCount > 0; }
};

class Bvh {
public:
    Bvh() = default;
    explicit Bvh(const MeshData& mesh);

    bool empty() const { return nodes_.empty(); }
    Aabb bounds() const;

    std::optional<float> raycast(const Ray& rayModel) const;
    std::vector<float> raycastAll(const Ray& rayModel) const;

    float volume() const;

    bool overlaps(const glm::mat4& worldFromThis, const Bvh& other, const glm::mat4& worldFromOther) const;

    const std::vector<BvhNode>& nodes() const { return nodes_; }
    const std::vector<Triangle>& triangles() const { return triangles_; }

private:
    void build(std::uint32_t nodeIndex, std::uint32_t firstTriangle, std::uint32_t triangleCount);
    bool leavesOverlap(const BvhNode& leaf, const Bvh& other, const BvhNode& otherLeaf,
                       const glm::mat4& thisFromOther) const;

    std::vector<BvhNode> nodes_;
    std::vector<Triangle> triangles_;
};
