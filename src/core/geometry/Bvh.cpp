#include "core/geometry/Bvh.h"

#include <glm/matrix.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace {

constexpr std::uint32_t kMaxLeafTriangles = 4;
constexpr int kVolumeSamplesPerAxis = 32;
constexpr float kSameHitDistance = 1e-5f;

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

std::optional<float> lengthInside(std::vector<float> hits)
{
    std::sort(hits.begin(), hits.end());
    hits.erase(std::unique(hits.begin(), hits.end(),
                           [](float first, float second) { return second - first < kSameHitDistance; }),
               hits.end());
    if (hits.size() % 2 != 0) {
        return std::nullopt;
    }
    float length = 0.0f;
    for (std::size_t i = 0; i < hits.size(); i += 2) {
        length += hits[i + 1] - hits[i];
    }
    return length;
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

std::vector<float> Bvh::raycastAll(const Ray& rayModel) const
{
    std::vector<float> hits;
    if (empty()) {
        return hits;
    }
    std::vector<std::uint32_t> pending{0};
    while (!pending.empty()) {
        const BvhNode& node = nodes_[pending.back()];
        pending.pop_back();
        if (!::raycast(rayModel, node.bounds).has_value()) {
            continue;
        }
        if (!node.isLeaf()) {
            pending.push_back(node.firstChild);
            pending.push_back(node.firstChild + 1);
            continue;
        }
        for (std::uint32_t i = 0; i < node.triangleCount; ++i) {
            if (const std::optional<float> t = ::raycast(rayModel, triangles_[node.firstTriangle + i])) {
                hits.push_back(*t);
            }
        }
    }
    return hits;
}

// 주의: 모델 메시에 구멍이 많아 닫힌 메시용 부피 공식은 틀린다. 세 축으로 광선을 쏴 안쪽 길이를 재고 가운데 값을 쓴다.
float Bvh::volume() const
{
    if (empty()) {
        return 0.0f;
    }
    const Aabb box = bounds();
    const glm::vec3 size = box.size();
    const float samples = static_cast<float>(kVolumeSamplesPerAxis);
    std::array<float, 3> estimates{};
    for (int axis = 0; axis < 3; ++axis) {
        const int u = (axis + 1) % 3;
        const int v = (axis + 2) % 3;
        Ray ray;
        ray.direction = glm::vec3(0.0f);
        ray.direction[axis] = 1.0f;
        ray.origin[axis] = box.min[axis] - 1.0f;
        float insideLength = 0.0f;
        int columnsWithHits = 0;
        int pairedColumns = 0;
        for (int i = 0; i < kVolumeSamplesPerAxis; ++i) {
            for (int j = 0; j < kVolumeSamplesPerAxis; ++j) {
                ray.origin[u] = box.min[u] + (static_cast<float>(i) + 0.5f) * size[u] / samples;
                ray.origin[v] = box.min[v] + (static_cast<float>(j) + 0.5f) * size[v] / samples;
                const std::vector<float> hits = raycastAll(ray);
                if (hits.empty()) {
                    continue;
                }
                ++columnsWithHits;
                if (const std::optional<float> length = lengthInside(hits)) {
                    ++pairedColumns;
                    insideLength += *length;
                }
            }
        }
        const float cellArea = size[u] * size[v] / (samples * samples);
        estimates[static_cast<std::size_t>(axis)] =
            pairedColumns == 0 ? 0.0f
                               : insideLength * cellArea * static_cast<float>(columnsWithHits) /
                                     static_cast<float>(pairedColumns);
    }
    std::sort(estimates.begin(), estimates.end());
    return estimates[1];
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
