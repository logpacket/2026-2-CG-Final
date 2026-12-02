#include "core/math/Triangle.h"

#include <glm/geometric.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace {

// 광선 방향이나 변이 정규화되지 않은 값이라 아주 작은 값만 평행으로 본다.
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

// axis 에 투영한 두 구간이 떨어져 있으면 그 축이 두 삼각형을 가른다. 길이가 0 인 축은 아무것도 가르지 않는다.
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
    // (u, v) 는 삼각형 안의 무게중심 좌표다. 둘 다 0 이상이고 합이 1 이하면 안쪽이다.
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

// 검사하는 축: 두 면 노멀, 변끼리의 외적 9개, 같은 평면에 놓였을 때를 위한 면 노멀 × 변 6개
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
