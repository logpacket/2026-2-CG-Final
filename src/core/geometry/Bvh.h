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
    std::uint32_t firstChild = 0;     // 내부 노드: 두 자식이 nodes 의 firstChild, firstChild + 1 에 있다
    std::uint32_t firstTriangle = 0;  // 리프: triangles 에서 이 노드의 삼각형이 시작하는 곳
    std::uint32_t triangleCount = 0;  // 리프의 삼각형 수. 0 이면 내부 노드다

    bool isLeaf() const { return triangleCount > 0; }
};

// 확장: 나누는 기준을 SAH(표면적 휴리스틱)로 바꾸면 검사가 더 빨라진다. 분할하는 곳(Bvh.cpp)만 바꾸면 된다.
// 주의: 모델 좌표계로 만든다. 다른 좌표계에서 검사하려면 광선이나 행렬을 모델 좌표계로 옮겨서 넘긴다.
class Bvh {
public:
    Bvh() = default;
    explicit Bvh(const MeshData& mesh);

    bool empty() const { return nodes_.empty(); }
    // nodes()[0] 이 루트다.
    const std::vector<BvhNode>& nodes() const { return nodes_; }
    // 리프 순서로 다시 늘어놓은 삼각형
    const std::vector<Triangle>& triangles() const { return triangles_; }

private:
    void build(std::uint32_t nodeIndex, std::uint32_t firstTriangle, std::uint32_t triangleCount);

    std::vector<BvhNode> nodes_;
    std::vector<Triangle> triangles_;
};

// 광선이 메시와 처음 만나는 거리 t. ray 는 BVH 와 같은 모델 좌표계다.
std::optional<float> raycast(const Bvh& bvh, const Ray& ray);

// 두 메시가 겹치거나 맞닿으면 true. worldFromA, worldFromB 는 각 메시의 모델 행렬이다.
// B 의 노드 상자를 A 의 좌표계로 옮겨 다시 감싼 AABB 로 비교한다. 상자가 조금 커질 수는 있어도 놓치는 겹침은 없다.
bool intersects(const Bvh& a, const glm::mat4& worldFromA, const Bvh& b, const glm::mat4& worldFromB);
