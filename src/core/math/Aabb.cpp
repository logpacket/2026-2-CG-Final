#include "core/math/Aabb.h"

#include <glm/common.hpp>
#include <glm/vec4.hpp>

namespace {

constexpr int kAxisCount = 3;

}  // namespace

void Aabb::expand(const glm::vec3& point)
{
    min = glm::min(min, point);
    max = glm::max(max, point);
}

bool Aabb::isEmpty() const
{
    return min.x > max.x || min.y > max.y || min.z > max.z;
}

bool Aabb::overlaps(const Aabb& other) const
{
    if (isEmpty() || other.isEmpty()) {
        return false;
    }
    return min.x <= other.max.x && other.min.x <= max.x && min.y <= other.max.y && other.min.y <= max.y &&
           min.z <= other.max.z && other.min.z <= max.z;
}

glm::vec3 Aabb::center() const
{
    return (min + max) * 0.5f;
}

glm::vec3 Aabb::size() const
{
    return max - min;
}

// 꼭짓점 8개를 하나씩 옮기는 대신 중심과 반지름만 옮긴다 (Arvo, Graphics Gems 1990). 결과는 같고 훨씬 빠르다.
// 새 반지름의 각 성분은 행렬의 회전·크기 부분을 절댓값으로 바꿔 원래 반지름에 곱한 값이다.
Aabb Aabb::transformed(const glm::mat4& matrix) const
{
    Aabb result;
    if (isEmpty()) {
        return result;
    }
    const glm::vec3 centerAfter(matrix * glm::vec4(center(), 1.0f));
    const glm::vec3 halfSize = size() * 0.5f;
    glm::vec3 halfSizeAfter(0.0f);
    for (int column = 0; column < kAxisCount; ++column) {
        halfSizeAfter += glm::abs(glm::vec3(matrix[column])) * halfSize[column];
    }
    result.min = centerAfter - halfSizeAfter;
    result.max = centerAfter + halfSizeAfter;
    return result;
}
