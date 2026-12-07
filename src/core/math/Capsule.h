// 캡슐(선분에서 일정한 반지름 안의 점 전체)과, 캡슐-삼각형 충돌에 쓰는 가장 가까운 점 계산.
#pragma once

#include "core/math/Aabb.h"
#include "core/math/Triangle.h"

#include <glm/vec3.hpp>

struct Capsule {
    glm::vec3 base{0.0f};
    glm::vec3 tip{0.0f};
    float radius = 0.0f;

    Aabb bounds() const;
};

struct SegmentTriangleClosest {
    glm::vec3 onSegment{0.0f};
    glm::vec3 onTriangle{0.0f};
};

// 주의: 넓이가 0 인 삼각형(세 점이 한 직선 위)은 넣지 않는다.
glm::vec3 closestPointOnTriangle(const glm::vec3& point, const Triangle& triangle);
SegmentTriangleClosest closestPoints(const glm::vec3& segmentStart, const glm::vec3& segmentEnd,
                                     const Triangle& triangle);
