#include "engine/scene/Transform.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

glm::mat4 Transform::matrix() const
{
    const glm::mat4 translation = glm::translate(glm::mat4(1.0f), position);
    const glm::mat4 rotationMatrix = glm::mat4_cast(rotation);
    const glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), scale);
    return translation * rotationMatrix * scaleMatrix;
}

// 부모의 균일 스케일을 전제로 한다.
Transform composeTransforms(const Transform& parent, const Transform& local)
{
    Transform result;
    result.position = parent.position + parent.rotation * (parent.scale * local.position);
    result.rotation = glm::normalize(parent.rotation * local.rotation);
    result.scale = parent.scale * local.scale;
    return result;
}

Transform placedOnFloor(const Transform& transform, const Aabb& localBounds, const glm::vec2& floorPositionXZ)
{
    Transform placed = transform;
    placed.position = glm::vec3(0.0f);
    const Aabb bounds = localBounds.transformed(placed.matrix());
    if (bounds.isEmpty()) {
        placed.position = glm::vec3(floorPositionXZ.x, 0.0f, floorPositionXZ.y);
        return placed;
    }
    const glm::vec3 center = bounds.center();
    placed.position = glm::vec3(floorPositionXZ.x - center.x, -bounds.min.y, floorPositionXZ.y - center.z);
    return placed;
}