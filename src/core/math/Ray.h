// 광선: 한 점에서 한 방향으로 뻗는 반직선. 마우스로 3D 물체를 고를 때 쓴다.
#pragma once

#include "core/math/Aabb.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <optional>

// 주의: t 는 direction 의 길이를 1 로 센다. 행렬로 옮긴 광선을 정규화하지 않아야 그 t 를 원래 공간에서도 쓸 수 있다.
struct Ray {
    glm::vec3 origin{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};

    glm::vec3 at(float t) const { return origin + direction * t; }
    Ray transformed(const glm::mat4& matrix) const;
};

glm::vec2 windowToNdc(const glm::vec2& pointWindow, const glm::vec2& windowSize);

Ray rayThroughNdc(const glm::vec2& ndc, const glm::mat4& inverseViewProjection);

std::optional<float> raycast(const Ray& ray, const Aabb& box);

std::optional<float> raycastHorizontalPlane(const Ray& ray, float y);
