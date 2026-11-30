#include "core/geometry/Bvh.h"

#include <glm/matrix.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace {

constexpr std::uint32_t kMaxLeafTriangles = 4;

std::vector<Triangle> trianglesOf(const MeshData& mesh)
{
    std::vector<Triangle> triangles;
    triangles.reserve(mesh.indices.size() / 3);
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        triangles.push_back({mesh.vertices[mesh.indices[i]].position,
                             mesh.vertices[mesh.indices[i + 1]].position,
                             mesh.vertices[mesh.indices[i + 2]].position});
    }
    return triangles;
}

// 무게중심의 3배. 비교에만 쓰므로 3 으로 나누지 않는다.
glm::vec3 centroidTimesThree(const Triangle& triangle)
{
    return triangle.a + triangle.b + triangle.c;
}

int longestAxis(const glm::vec3& size)
{
    if (size.x >= size.y && size.x >= size.z) {
        return 0;
    }
    return size.y >= size.z ? 1 : 2;
}

Triangle transformed(const Triangle& triangle, const glm::mat4& matrix)
{
    return {glm::vec3(matrix * glm::vec4(triangle.a, 1.0f)), glm::vec3(matrix * glm::vec4(triangle.b, 1.0f)),
            glm::vec3(matrix * glm::vec4(triangle.c, 1.0f))};
}

float volume(const Aabb& box)
{
    const glm::vec3 size = box.size();
    return size.x * size.y * size.z;
}

bool leavesIntersect(const Bvh& a, const BvhNode& leafA, const Bvh& b, const BvhNode& leafB,
                     const glm::mat4& aFromB)
{
    for (std::uint32_t j = 0; j < leafB.triangleCount; ++j) {
        const Triangle triangleB = transformed(b.triangles()[leafB.firstTriangle + j], aFromB);
        for (std::uint32_t i = 0; i < leafA.triangleCount; ++i) {
            if (intersects(a.triangles()[leafA.firstTriangle + i], triangleB)) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace

Bvh::Bvh(const MeshData& mesh) : triangles_(trianglesOf(mesh))
{
    if (triangles_.empty()) {
        return;
    }
    nodes_.reserve(2 * triangles_.size() / kMaxLeafTriangles + 1);
    nodes_.emplace_back();
    build(0, 0, static_cast<std::uint32_t>(triangles_.size()));
}

// 가장 긴 축을 따라 무게중심의 중앙값에서 둘로 나눈다. 늘 절반씩 나뉘므로 트리 깊이가 log2(삼각형 수) 쯤으로 고르다.
void Bvh::build(std::uint32_t nodeIndex, std::uint32_t firstTriangle, std::uint32_t triangleCount)
{
    const auto first = triangles_.begin() + static_cast<std::ptrdiff_t>(firstTriangle);
    const auto last = first + static_cast<std::ptrdiff_t>(triangleCount);
    BvhNode node;
    Aabb centroidBounds;
    for (auto it = first; it != last; ++it) {
        node.bounds.expand(it->a);
        node.bounds.expand(it->b);
        node.bounds.expand(it->c);
        centroidBounds.expand(centroidTimesThree(*it));
    }
    if (triangleCount <= kMaxLeafTriangles) {
        node.firstTriangle = firstTriangle;
        node.triangleCount = triangleCount;
        nodes_[nodeIndex] = node;
        return;
    }

    const int axis = longestAxis(centroidBounds.size());
    const std::uint32_t half = triangleCount / 2;
    const auto middle = first + static_cast<std::ptrdiff_t>(half);
    std::nth_element(first, middle, last, [axis](const Triangle& lhs, const Triangle& rhs) {
        return centroidTimesThree(lhs)[axis] < centroidTimesThree(rhs)[axis];
    });

    node.firstChild = static_cast<std::uint32_t>(nodes_.size());
    nodes_[nodeIndex] = node;
    nodes_.emplace_back();
    nodes_.emplace_back();
    build(node.firstChild, firstTriangle, half);
    build(node.firstChild + 1, firstTriangle + half, triangleCount - half);
}

std::optional<float> raycast(const Bvh& bvh, const Ray& ray)
{
    if (bvh.empty()) {
        return std::nullopt;
    }
    std::optional<float> nearest;
    std::vector<std::uint32_t> pending{0};
    while (!pending.empty()) {
        const BvhNode& node = bvh.nodes()[pending.back()];
        pending.pop_back();
        // 이미 찾은 교차보다 먼 상자는 볼 필요가 없다.
        const std::optional<float> boxDistance = intersect(ray, node.bounds);
        if (!boxDistance.has_value() || (nearest.has_value() && *boxDistance > *nearest)) {
            continue;
        }
        if (!node.isLeaf()) {
            pending.push_back(node.firstChild);
            pending.push_back(node.firstChild + 1);
            continue;
        }
        for (std::uint32_t i = 0; i < node.triangleCount; ++i) {
            const std::optional<float> t = intersect(ray, bvh.triangles()[node.firstTriangle + i]);
            if (t.has_value() && (!nearest.has_value() || *t < *nearest)) {
                nearest = t;
            }
        }
    }
    return nearest;
}

// 두 트리를 함께 내려간다. 상자가 겹치는 노드 쌍만 남기고, 둘 다 리프가 되면 삼각형끼리 검사한다.
bool intersects(const Bvh& a, const glm::mat4& worldFromA, const Bvh& b, const glm::mat4& worldFromB)
{
    if (a.empty() || b.empty()) {
        return false;
    }
    const glm::mat4 aFromB = glm::inverse(worldFromA) * worldFromB;
    // B 의 노드 상자를 A 좌표계로 옮긴 값. 실제로 방문하는 노드만 처음 볼 때 한 번 계산한다.
    std::vector<Aabb> boundsBInA(b.nodes().size());
    std::vector<bool> isBoundsKnown(b.nodes().size(), false);
    const auto boundsOfB = [&](std::uint32_t index) -> const Aabb& {
        if (!isBoundsKnown[index]) {
            boundsBInA[index] = b.nodes()[index].bounds.transformed(aFromB);
            isBoundsKnown[index] = true;
        }
        return boundsBInA[index];
    };

    std::vector<std::pair<std::uint32_t, std::uint32_t>> pending{{0, 0}};
    while (!pending.empty()) {
        const auto [indexA, indexB] = pending.back();
        pending.pop_back();
        const BvhNode& nodeA = a.nodes()[indexA];
        const BvhNode& nodeB = b.nodes()[indexB];
        const Aabb& boundsB = boundsOfB(indexB);
        if (!nodeA.bounds.overlaps(boundsB)) {
            continue;
        }
        if (nodeA.isLeaf() && nodeB.isLeaf()) {
            if (leavesIntersect(a, nodeA, b, nodeB, aFromB)) {
                return true;
            }
            continue;
        }
        // 리프가 아닌 쪽을, 둘 다 내부 노드면 상자가 큰 쪽을 나눈다.
        const bool splitA = !nodeA.isLeaf() && (nodeB.isLeaf() || volume(nodeA.bounds) >= volume(boundsB));
        if (splitA) {
            pending.emplace_back(nodeA.firstChild, indexB);
            pending.emplace_back(nodeA.firstChild + 1, indexB);
        } else {
            pending.emplace_back(indexA, nodeB.firstChild);
            pending.emplace_back(indexA, nodeB.firstChild + 1);
        }
    }
    return false;
}
