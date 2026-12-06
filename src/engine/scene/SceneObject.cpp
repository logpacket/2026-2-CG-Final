#include "engine/scene/SceneObject.h"

#include <glm/mat4x4.hpp>

Aabb worldBounds(const SceneObject& object)
{
    return object.localBounds.transformed(object.transform.matrix());
}

bool overlaps(const SceneObject& first, const SceneObject& second)
{
    if (first.bvh == nullptr || second.bvh == nullptr) {
        return false;
    }
    if (!worldBounds(first).overlaps(worldBounds(second))) {
        return false;
    }
    return first.bvh->overlaps(first.transform.matrix(), *second.bvh, second.transform.matrix());
}
