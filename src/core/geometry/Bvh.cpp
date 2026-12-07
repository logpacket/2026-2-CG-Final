#include "core/geometry/Bvh.h"

#include <glm/matrix.hpp>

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

glm::vec3 centroid(const Triangle& triangle)
{
    return (triangle.a + triangle.b + triangle.c) / 3.0f;
}

int longestAxis(const glm::vec3& size)
{
    if (size.x >= size.y && size.x >= size.z) {
        return 0;
    }
    return size.y >= size.z ? 1 : 2;
}

float volume(const Aabb& box)
{
    const glm::vec3 size = box.size();
    return size.x * size.y * size.z;
}

bool splitsFirst(const BvhNode& first, const BvhNode& second, const Aabb& secondBounds)
{
    return !first.isLeaf() && (second.isLeaf() || volume(first.bounds) >= volume(secondBounds));
}

// 큰 삼각형은 경계 상자가 커서 상자끼리는 겹쳐도 삼각형은 멀리 있을 수 있다. 그런 쌍을 일찍 버린다.
bool leafTouchesBox(const std::vector<Triangle>& triangles, const BvhNode& leaf, const glm::mat4* transform,
                    const Aabb& box)
{
    for (std::uint32_t i = 0; i < leaf.triangleCount; ++i) {
        const Triangle& triangle = triangles[leaf.firstTriangle + i];
        if ((transform == nullptr ? triangle : triangle.transformed(*transform)).overlaps(box)) {
            return true;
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
        centroidBounds.expand(centroid(*it));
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
        return centroid(lhs)[axis] < centroid(rhs)[axis];
    });

    node.firstChild = static_cast<std::uint32_t>(nodes_.size());
    nodes_[nodeIndex] = node;
    nodes_.emplace_back();
    nodes_.emplace_back();
    build(node.firstChild, firstTriangle, half);
    build(node.firstChild + 1, firstTriangle + half, triangleCount - half);
}

Aabb Bvh::bounds() const
{
    return empty() ? Aabb{} : nodes_.front().bounds;
}

std::optional<float> Bvh::raycast(const Ray& rayModel) const
{
    if (empty()) {
        return std::nullopt;
    }
    std::optional<float> nearest;
    std::vector<std::uint32_t> pending{0};
    while (!pending.empty()) {
        const BvhNode& node = nodes_[pending.back()];
        pending.pop_back();
        const std::optional<float> boxDistance = ::raycast(rayModel, node.bounds);
        if (!boxDistance.has_value() || (nearest.has_value() && *boxDistance > *nearest)) {
            continue;
        }
        if (!node.isLeaf()) {
            pending.push_back(node.firstChild);
            pending.push_back(node.firstChild + 1);
            continue;
        }
        for (std::uint32_t i = 0; i < node.triangleCount; ++i) {
            const std::optional<float> t = ::raycast(rayModel, triangles_[node.firstTriangle + i]);
            if (t.has_value() && (!nearest.has_value() || *t < *nearest)) {
                nearest = t;
            }
        }
    }
    return nearest;
}

std::vector<Triangle> Bvh::trianglesNear(const Aabb& boxModel) const
{
    std::vector<Triangle> found;
    if (empty()) {
        return found;
    }
    std::vector<std::uint32_t> pending{0};
    while (!pending.empty()) {
        const BvhNode& node = nodes_[pending.back()];
        pending.pop_back();
        if (!node.bounds.overlaps(boxModel)) {
            continue;
        }
        if (!node.isLeaf()) {
            pending.push_back(node.firstChild);
            pending.push_back(node.firstChild + 1);
            continue;
        }
        for (std::uint32_t i = 0; i < node.triangleCount; ++i) {
            const Triangle& triangle = triangles_[node.firstTriangle + i];
            Aabb triangleBounds;
            triangleBounds.expand(triangle.a);
            triangleBounds.expand(triangle.b);
            triangleBounds.expand(triangle.c);
            if (triangleBounds.overlaps(boxModel)) {
                found.push_back(triangle);
            }
        }
    }
    return found;
}

bool Bvh::overlaps(const glm::mat4& worldFromThis, const Bvh& other, const glm::mat4& worldFromOther) const
{
    if (empty() || other.empty()) {
        return false;
    }
    const glm::mat4 thisFromOther = glm::inverse(worldFromThis) * worldFromOther;
    std::vector<std::optional<Aabb>> otherBoundsHere(other.nodes_.size());
    const auto boundsOfOther = [&](std::uint32_t index) -> const Aabb& {
        std::optional<Aabb>& cached = otherBoundsHere[index];
        if (!cached.has_value()) {
            cached = other.nodes_[index].bounds.transformed(thisFromOther);
        }
        return *cached;
    };

    std::vector<std::pair<std::uint32_t, std::uint32_t>> pending{{0, 0}};
    while (!pending.empty()) {
        const auto [index, otherIndex] = pending.back();
        pending.pop_back();
        const BvhNode& node = nodes_[index];
        const BvhNode& otherNode = other.nodes_[otherIndex];
        const Aabb& otherBounds = boundsOfOther(otherIndex);
        if (!node.bounds.overlaps(otherBounds)) {
            continue;
        }
        if (node.isLeaf() && otherNode.isLeaf()) {
            if (leavesOverlap(node, other, otherNode, thisFromOther)) {
                return true;
            }
        } else if ((otherNode.isLeaf() &&
                    !leafTouchesBox(other.triangles_, otherNode, &thisFromOther, node.bounds)) ||
                   (node.isLeaf() && !leafTouchesBox(triangles_, node, nullptr, otherBounds))) {
            continue;
        } else if (splitsFirst(node, otherNode, otherBounds)) {
            pending.emplace_back(node.firstChild, otherIndex);
            pending.emplace_back(node.firstChild + 1, otherIndex);
        } else {
            pending.emplace_back(index, otherNode.firstChild);
            pending.emplace_back(index, otherNode.firstChild + 1);
        }
    }
    return false;
}

bool Bvh::leavesOverlap(const BvhNode& leaf, const Bvh& other, const BvhNode& otherLeaf,
                        const glm::mat4& thisFromOther) const
{
    for (std::uint32_t j = 0; j < otherLeaf.triangleCount; ++j) {
        const Triangle otherHere = other.triangles_[otherLeaf.firstTriangle + j].transformed(thisFromOther);
        for (std::uint32_t i = 0; i < leaf.triangleCount; ++i) {
            if (triangles_[leaf.firstTriangle + i].overlaps(otherHere)) {
                return true;
            }
        }
    }
    return false;
}
