// 삼각형 하나와 그것을 쓰는 교차 검사: 광선-삼각형, 삼각형-삼각형.
#pragma once

#include "core/math/Aabb.h"
#include "core/math/Ray.h"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <optional>

struct Triangle {
    glm::vec3 a{0.0f};
    glm::vec3 b{0.0f};
    glm::vec3 c{0.0f};

    Triangle transformed(const glm::mat4& matrix) const;
    Aabb bounds() const;
    bool overlaps(const Triangle& other) const;
    bool overlaps(const Aabb& box) const;
};

std::optional<float> raycast(const Ray& ray, const Triangle& triangle);
