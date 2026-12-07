#include "core/math/Triangle.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace {

constexpr float kParallelEpsilon = 1e-12f;
constexpr float kMinAxisLengthSquared = 1e-12f;

struct Interval {
    float min = 0.0f;
    float max = 0.0f;
};

Interval project(const Triangle& triangle, const glm::vec3& axis)
{
    const float a = glm::dot(triangle.a, axis);
    const float b = glm::dot(triangle.b, axis);
    const float c = glm::dot(triangle.c, axis);
    return {std::min({a, b, c}), std::max({a, b, c})};
}

bool separates(const glm::vec3& axis, const Triangle& first, const Triangle& second)
{
    if (glm::dot(axis, axis) < kMinAxisLengthSquared) {
        return false;
    }
    const Interval p = project(first, axis);
    const Interval q = project(second, axis);
    return p.max < q.min || q.max < p.min;
}

std::array<glm::vec3, 3> edgesOf(const Triangle& triangle)
{
    return {triangle.b - triangle.a, triangle.c - triangle.b, triangle.a - triangle.c};
}

bool separatesFromBox(const glm::vec3& axis, const Triangle& centered, const glm::vec3& halfSize)
{
    if (glm::dot(axis, axis) < kMinAxisLengthSquared) {
        return false;
    }
    const Interval p = project(centered, axis);
    const float radius = glm::dot(halfSize, glm::abs(axis));
    return p.min > radius || p.max < -radius;
}

}  // namespace

std::optional<float> raycast(const Ray& ray, const Triangle& triangle)
{
    const glm::vec3 edge1 = triangle.b - triangle.a;
    const glm::vec3 edge2 = triangle.c - triangle.a;
    const glm::vec3 p = glm::cross(ray.direction, edge2);
    const float determinant = glm::dot(edge1, p);
    if (std::abs(determinant) < kParallelEpsilon) {
        return std::nullopt;
    }
    const float inverse = 1.0f / determinant;
    const glm::vec3 s = ray.origin - triangle.a;
    const float u = glm::dot(s, p) * inverse;
    if (u < 0.0f || u > 1.0f) {
        return std::nullopt;
    }
    const glm::vec3 q = glm::cross(s, edge1);
    const float v = glm::dot(ray.direction, q) * inverse;
    if (v < 0.0f || u + v > 1.0f) {
        return std::nullopt;
    }
    const float t = glm::dot(edge2, q) * inverse;
    if (t < 0.0f) {
        return std::nullopt;
    }
    return t;
}

Triangle Triangle::transformed(const glm::mat4& matrix) const
{
    return {glm::vec3(matrix * glm::vec4(a, 1.0f)), glm::vec3(matrix * glm::vec4(b, 1.0f)),
            glm::vec3(matrix * glm::vec4(c, 1.0f))};
}

Aabb Triangle::bounds() const
{
    Aabb box;
    box.expand(a);
    box.expand(b);
    box.expand(c);
    return box;
}

bool Triangle::overlaps(const Triangle& other) const
{
    const Triangle& first = *this;
    const Triangle& second = other;
    const std::array<glm::vec3, 3> edgesA = edgesOf(first);
    const std::array<glm::vec3, 3> edgesB = edgesOf(second);
    const glm::vec3 normalA = glm::cross(edgesA[0], edgesA[1]);
    const glm::vec3 normalB = glm::cross(edgesB[0], edgesB[1]);

    if (separates(normalA, first, second) || separates(normalB, first, second)) {
        return false;
    }
    for (const glm::vec3& edgeA : edgesA) {
        for (const glm::vec3& edgeB : edgesB) {
            if (separates(glm::cross(edgeA, edgeB), first, second)) {
                return false;
            }
        }
    }
    for (std::size_t i = 0; i < edgesA.size(); ++i) {
        if (separates(glm::cross(normalA, edgesA[i]), first, second) ||
            separates(glm::cross(normalB, edgesB[i]), first, second)) {
            return false;
        }
    }
    return true;
}

bool Triangle::overlaps(const Aabb& box) const
{
    if (box.isEmpty()) {
        return false;
    }
    const glm::vec3 center = box.center();
    const glm::vec3 halfSize = box.size() * 0.5f;
    const Triangle centered{a - center, b - center, c - center};
    const std::array<glm::vec3, 3> boxAxes{glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f),
                                           glm::vec3(0.0f, 0.0f, 1.0f)};
    const std::array<glm::vec3, 3> edges = edgesOf(centered);

    for (const glm::vec3& axis : boxAxes) {
        if (separatesFromBox(axis, centered, halfSize)) {
            return false;
        }
    }
    if (separatesFromBox(glm::cross(edges[0], edges[1]), centered, halfSize)) {
        return false;
    }
    for (const glm::vec3& axis : boxAxes) {
        for (const glm::vec3& edge : edges) {
            if (separatesFromBox(glm::cross(axis, edge), centered, halfSize)) {
                return false;
            }
        }
    }
    return true;
}
