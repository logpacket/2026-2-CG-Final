// 광선: 한 점에서 한 방향으로 뻗는 반직선. 마우스로 3D 물체를 고를 때 쓴다.
#pragma once

#include "core/math/Aabb.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <optional>

// 주의: direction 은 단위 벡터가 아니어도 된다. 교차 거리 t 는 direction 길이를 1 로 센다.
//       그래서 광선을 행렬로 옮긴 뒤 정규화하지 않으면, 옮긴 공간에서 구한 t 를 원래 공간에서도 그대로 쓸 수 있다.
struct Ray {
    glm::vec3 origin{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};

    glm::vec3 at(float t) const { return origin + direction * t; }
    // matrix 로 옮긴 광선. 방향을 정규화하지 않으므로 옮긴 공간에서 구한 t 를 원래 공간에서도 쓸 수 있다.
    Ray transformed(const glm::mat4& matrix) const;
};

// 창 좌표(왼쪽 위가 원점, y 가 아래로)를 NDC(가운데가 원점, y 가 위로, -1 ~ 1)로 바꾼다.
glm::vec2 windowToNdc(const glm::vec2& pointWindow, const glm::vec2& windowSize);

// 화면 위의 점(NDC)을 지나는 월드 광선. 시작점은 near 평면 위에 있고 방향은 단위 벡터다.
// inverseViewProjection 은 inverse(projection * view) 다.
Ray rayThroughNdc(const glm::vec2& ndc, const glm::mat4& inverseViewProjection);

// 광선이 상자와 처음 만나는 거리 t (0 이상). 시작점이 상자 안이면 0 이다.
std::optional<float> raycast(const Ray& ray, const Aabb& box);

// 광선이 높이 y 인 수평면과 만나는 거리 t (0 이상). 평면과 평행하거나 평면이 뒤쪽에 있으면 nullopt.
std::optional<float> raycastHorizontalPlane(const Ray& ray, float y);
