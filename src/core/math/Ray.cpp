#include "core/math/Ray.h"

#include <glm/geometric.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace {

constexpr float kParallelEpsilon = 1e-8f;
constexpr int kAxisCount = 3;

}  // namespace

Ray Ray::transformed(const glm::mat4& matrix) const
{
    return {glm::vec3(matrix * glm::vec4(origin, 1.0f)), glm::vec3(matrix * glm::vec4(direction, 0.0f))};
}

glm::vec2 windowToNdc(const glm::vec2& pointWindow, const glm::vec2& windowSize)
{
    if (windowSize.x <= 0.0f || windowSize.y <= 0.0f) {
        return glm::vec2(0.0f);
    }
    return {2.0f * pointWindow.x / windowSize.x - 1.0f, 1.0f - 2.0f * pointWindow.y / windowSize.y};
}

Ray rayThroughNdc(const glm::vec2& ndc, const glm::mat4& inverseViewProjection)
{
    // NDC 의 깊이 -1 이 near 평면, 1 이 far 평면이다 (GL 기본값).
    const glm::vec4 nearPoint = inverseViewProjection * glm::vec4(ndc, -1.0f, 1.0f);
    const glm::vec4 farPoint = inverseViewProjection * glm::vec4(ndc, 1.0f, 1.0f);
    const glm::vec3 nearWorld = glm::vec3(nearPoint) / nearPoint.w;
    const glm::vec3 farWorld = glm::vec3(farPoint) / farPoint.w;
    return {nearWorld, glm::normalize(farWorld - nearWorld)};
}

// 슬랩 방법: 축마다 광선이 두 평면 사이에 있는 구간을 구하고, 세 구간이 모두 겹치는 곳이 상자 안이다.
std::optional<float> raycast(const Ray& ray, const Aabb& box)
{
    if (box.isEmpty()) {
        return std::nullopt;
    }
    float tEnter = 0.0f;
    float tExit = std::numeric_limits<float>::max();
    for (int axis = 0; axis < kAxisCount; ++axis) {
        const float origin = ray.origin[axis];
        const float direction = ray.direction[axis];
        if (std::abs(direction) < kParallelEpsilon) {
            if (origin < box.min[axis] || origin > box.max[axis]) {
                return std::nullopt;
            }
            continue;
        }
        float t0 = (box.min[axis] - origin) / direction;
        float t1 = (box.max[axis] - origin) / direction;
        if (t0 > t1) {
            std::swap(t0, t1);
        }
        tEnter = std::max(tEnter, t0);
        tExit = std::min(tExit, t1);
        if (tEnter > tExit) {
            return std::nullopt;
        }
    }
    return tEnter;
}

std::optional<float> raycastHorizontalPlane(const Ray& ray, float y)
{
    if (std::abs(ray.direction.y) < kParallelEpsilon) {
        return std::nullopt;
    }
    const float t = (y - ray.origin.y) / ray.direction.y;
    if (t < 0.0f) {
        return std::nullopt;
    }
    return t;
}
