// 물체의 위치 · 회전 · 크기와, 그것을 합친 모델 행렬.
#pragma once

#include "core/math/Aabb.h"

#include <glm/ext/quaternion_float.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

struct Transform {
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 matrix() const;
};

Transform composeTransforms(const Transform& parent, const Transform& local);

Transform placedOnFloor(const Transform& transform, const Aabb& localBounds,
                        const glm::vec2& floorPositionXZ);