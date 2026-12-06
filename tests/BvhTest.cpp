#include "core/geometry/Bvh.h"

#include "core/geometry/Primitives.h"
#include "TestFramework.h"

#include <glm/ext/quaternion_float.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec4.hpp>

#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace {

constexpr float kTolerance = 1e-4f;

class Random {
public:
    explicit Random(std::uint32_t seed) : state_(seed) {}

    float next()
    {
        state_ = state_ * 1664525U + 1013904223U;
        return static_cast<float>(state_ >> 8U) / 16777216.0f;
    }
    float between(float low, float high) { return low + (high - low) * next(); }

private:
    std::uint32_t state_;
};

MeshData wavyGrid(int n)
{
    MeshData mesh;
    for (int z = 0; z <= n; ++z) {
        for (int x = 0; x <= n; ++x) {
            Vertex vertex;
            vertex.position =
                glm::vec3(static_cast<float>(x),
                          std::sin(0.7f * static_cast<float>(x)) * std::cos(0.5f * static_cast<float>(z)),
                          static_cast<float>(z));
            mesh.vertices.push_back(vertex);
        }
    }
    const auto row = static_cast<std::uint32_t>(n + 1);
    for (std::uint32_t z = 0; z + 1 < row; ++z) {
        for (std::uint32_t x = 0; x + 1 < row; ++x) {
            const std::uint32_t i = z * row + x;
            for (const std::uint32_t corner : {i, i + row, i + 1, i + 1, i + row, i + row + 1}) {
                mesh.indices.push_back(corner);
            }
        }
    }
    return mesh;
}

std::optional<float> raycastEveryTriangle(const Bvh& bvh, const Ray& ray)
{
    std::optional<float> nearest;
    for (const Triangle& triangle : bvh.triangles()) {
        const std::optional<float> t = raycast(ray, triangle);
        if (t.has_value() && (!nearest.has_value() || *t < *nearest)) {
            nearest = t;
        }
    }
    return nearest;
}

bool overlapsEveryPair(const Bvh& a, const glm::mat4& worldFromA, const Bvh& b, const glm::mat4& worldFromB)
{
    for (const Triangle& triangleA : a.triangles()) {
        const Triangle worldA = triangleA.transformed(worldFromA);
        for (const Triangle& triangleB : b.triangles()) {
            if (worldA.overlaps(triangleB.transformed(worldFromB))) {
                return true;
            }
        }
    }
    return false;
}

bool contains(const Aabb& outer, const Aabb& inner)
{
    return glm::all(glm::lessThanEqual(outer.min - kTolerance, inner.min)) &&
           glm::all(glm::greaterThanEqual(outer.max + kTolerance, inner.max));
}

glm::mat4 randomPlacement(Random& random, const glm::vec3& low, const glm::vec3& high)
{
    const glm::vec3 position(random.between(low.x, high.x), random.between(low.y, high.y),
                             random.between(low.z, high.z));
    const glm::vec3 axis =
        glm::normalize(glm::vec3(random.between(-1.0f, 1.0f), random.between(-1.0f, 1.0f), 1.0f));
    const glm::quat rotation = glm::angleAxis(random.between(0.0f, 6.28f), axis);
    return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation);
}

MeshData withMesh(MeshData mesh, const MeshData& other, const glm::vec3& offset)
{
    const auto first = static_cast<std::uint32_t>(mesh.vertices.size());
    for (Vertex vertex : other.vertices) {
        vertex.position += offset;
        mesh.vertices.push_back(vertex);
    }
    for (const std::uint32_t index : other.indices) {
        mesh.indices.push_back(first + index);
    }
    return mesh;
}

}  // namespace

TEST_CASE(bvhLeavesHoldEveryTriangleExactlyOnce)
{
    const MeshData mesh = wavyGrid(12);
    const Bvh bvh(mesh);
    CHECK(bvh.triangles().size() == mesh.indices.size() / 3);

    std::vector<int> owners(bvh.triangles().size(), 0);
    for (const BvhNode& node : bvh.nodes()) {
        for (std::uint32_t i = 0; i < node.triangleCount; ++i) {
            ++owners.at(node.firstTriangle + i);
        }
    }
    for (const int count : owners) {
        CHECK(count == 1);
    }
}

TEST_CASE(bvhNodeBoxesContainTheirChildrenAndTriangles)
{
    const Bvh bvh(wavyGrid(12));
    for (const BvhNode& node : bvh.nodes()) {
        if (!node.isLeaf()) {
            CHECK(contains(node.bounds, bvh.nodes().at(node.firstChild).bounds));
            CHECK(contains(node.bounds, bvh.nodes().at(node.firstChild + 1).bounds));
            continue;
        }
        for (std::uint32_t i = 0; i < node.triangleCount; ++i) {
            const Triangle& triangle = bvh.triangles().at(node.firstTriangle + i);
            Aabb box;
            box.expand(triangle.a);
            box.expand(triangle.b);
            box.expand(triangle.c);
            CHECK(contains(node.bounds, box));
        }
    }
}

TEST_CASE(bvhRaycastMatchesEveryTriangleCheck)
{
    const int size = 10;
    const Bvh bvh(wavyGrid(size));
    Random random(7);
    int hits = 0;
    for (int i = 0; i < 64; ++i) {
        const float extent = static_cast<float>(size);
        const glm::vec3 origin(random.between(-2.0f, extent + 2.0f), random.between(2.0f, 5.0f),
                               random.between(-2.0f, extent + 2.0f));
        const glm::vec3 aim(random.between(0.0f, extent), random.between(-1.0f, 1.0f),
                            random.between(0.0f, extent));
        const Ray ray{origin, aim - origin};

        const std::optional<float> expected = raycastEveryTriangle(bvh, ray);
        const std::optional<float> actual = bvh.raycast(ray);
        CHECK(actual.has_value() == expected.has_value());
        if (actual.has_value() && expected.has_value()) {
            CHECK_NEAR(*actual, *expected, kTolerance);
            ++hits;
        }
    }
    CHECK(hits > 0);
}

TEST_CASE(bvhOverlapMatchesEveryTrianglePairCheck)
{
    const Bvh grid(wavyGrid(8));
    const Bvh box(makeBox(glm::vec3(1.0f, 0.6f, 1.0f)));
    const glm::mat4 gridModel = glm::translate(glm::mat4(1.0f), glm::vec3(-4.0f, 0.0f, -4.0f));
    Random random(42);
    int overlapping = 0;
    int separate = 0;
    for (int i = 0; i < 48; ++i) {
        const glm::mat4 boxModel =
            randomPlacement(random, glm::vec3(-5.0f, -1.5f, -5.0f), glm::vec3(5.0f, 1.5f, 5.0f));
        const bool expected = overlapsEveryPair(grid, gridModel, box, boxModel);
        CHECK(grid.overlaps(gridModel, box, boxModel) == expected);
        CHECK(box.overlaps(boxModel, grid, gridModel) == expected);
        ++(expected ? overlapping : separate);
    }
    CHECK(overlapping > 0);
    CHECK(separate > 0);
}

TEST_CASE(emptyBvhNeverHits)
{
    const Bvh empty;
    const Bvh box(makeBox(glm::vec3(1.0f)));
    CHECK(empty.empty());
    CHECK(!empty.raycast(Ray{glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f)}).has_value());
    CHECK(!empty.overlaps(glm::mat4(1.0f), box, glm::mat4(1.0f)));
    CHECK(empty.bounds().isEmpty());
    CHECK(empty.volume() == 0.0f);
}

TEST_CASE(boxVolumeIsWidthTimesHeightTimesDepth)
{
    CHECK_NEAR(Bvh(makeBox(glm::vec3(2.0f, 1.0f, 0.5f))).volume(), 1.0, 1e-3);
}

TEST_CASE(boxMissingOneFaceStillHasItsVolume)
{
    MeshData open = makeBox(glm::vec3(2.0f, 1.0f, 0.5f));
    open.indices.resize(open.indices.size() - 6);
    CHECK_NEAR(Bvh(open).volume(), 1.0, 1e-3);
}

TEST_CASE(separateBoxesInOneMeshAddUp)
{
    const MeshData box = makeBox(glm::vec3(1.0f));
    CHECK_NEAR(Bvh(withMesh(box, box, glm::vec3(3.0f, 0.0f, 0.0f))).volume(), 2.0, 1e-3);
}
