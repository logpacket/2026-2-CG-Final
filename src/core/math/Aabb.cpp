#include "core/math/Aabb.h"

#include <glm/common.hpp>
#include <glm/vec4.hpp>
#include <glm/vector_relational.hpp>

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

bool Aabb::contains(const Aabb& inner) const
{
    return !isEmpty() && glm::all(glm::lessThanEqual(min, inner.min)) &&
           glm::all(glm::lessThanEqual(inner.max, max));
}

Aabb Aabb::grown(float margin) const
{
    Aabb result = *this;
    result.min -= glm::vec3(margin);
    result.max += glm::vec3(margin);
    return result;
}

glm::vec3 Aabb::center() const
{
    return (min + max) * 0.5f;
}

glm::vec3 Aabb::size() const
{
    return max - min;
}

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
