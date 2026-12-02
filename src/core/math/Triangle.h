// 삼각형 하나와 그것을 쓰는 교차 검사: 광선-삼각형, 삼각형-삼각형.
#pragma once

#include "core/math/Ray.h"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <optional>

struct Triangle {
    glm::vec3 a{0.0f};
    glm::vec3 b{0.0f};
    glm::vec3 c{0.0f};

    // matrix 로 세 꼭짓점을 옮긴 삼각형
    Triangle transformed(const glm::mat4& matrix) const;
    // 두 삼각형이 겹치거나 맞닿으면 true. 분리축 정리로, 두 삼각형을 가르는 축이 하나라도 있으면 떨어져 있다.
    bool overlaps(const Triangle& other) const;
};

// 광선이 삼각형과 만나는 거리 t (0 이상). 앞면과 뒷면 모두 맞는다. (Möller–Trumbore)
std::optional<float> raycast(const Ray& ray, const Triangle& triangle);
