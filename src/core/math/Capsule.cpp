#include "core/math/Capsule.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <array>
#include <cmath>
#include <optional>

namespace {

constexpr float kDegenerateLengthSquared = 1e-12f;
constexpr float kParallelEpsilon = 1e-12f;

struct PointPair {
    glm::vec3 first{0.0f};
    glm::vec3 second{0.0f};

    float distanceSquared() const
    {
        const glm::vec3 offset = first - second;
        return glm::dot(offset, offset);
    }
};

PointPair closestOnSegments(const glm::vec3& p1, const glm::vec3& q1, const glm::vec3& p2,
                            const glm::vec3& q2)
{
    const glm::vec3 d1 = q1 - p1;
    const glm::vec3 d2 = q2 - p2;
    const glm::vec3 r = p1 - p2;
    const float a = glm::dot(d1, d1);
    const float e = glm::dot(d2, d2);
    const float f = glm::dot(d2, r);
    if (a <= kDegenerateLengthSquared && e <= kDegenerateLengthSquared) {
        return {p1, p2};
    }
    float s = 0.0f;
    float t = 0.0f;
    if (a <= kDegenerateLengthSquared) {
        t = glm::clamp(f / e, 0.0f, 1.0f);
    } else {
        const float c = glm::dot(d1, r);
        if (e <= kDegenerateLengthSquared) {
            s = glm::clamp(-c / a, 0.0f, 1.0f);
        } else {
            const float b = glm::dot(d1, d2);
            const float denominator = a * e - b * b;
            s = denominator > kParallelEpsilon ? glm::clamp((b * f - c * e) / denominator, 0.0f, 1.0f) : 0.0f;
            t = (b * s + f) / e;
            if (t < 0.0f) {
                t = 0.0f;
                s = glm::clamp(-c / a, 0.0f, 1.0f);
            } else if (t > 1.0f) {
                t = 1.0f;
                s = glm::clamp((b - c) / a, 0.0f, 1.0f);
            }
        }
    }
    return {p1 + d1 * s, p2 + d2 * t};
}

std::optional<glm::vec3> segmentHit(const glm::vec3& start, const glm::vec3& end, const Triangle& triangle)
{
    const glm::vec3 direction = end - start;
    const glm::vec3 edge1 = triangle.b - triangle.a;
    const glm::vec3 edge2 = triangle.c - triangle.a;
    const glm::vec3 p = glm::cross(direction, edge2);
    const float determinant = glm::dot(edge1, p);
    if (std::abs(determinant) < kParallelEpsilon) {
        return std::nullopt;
    }
    const float inverse = 1.0f / determinant;
    const glm::vec3 s = start - triangle.a;
    const float u = glm::dot(s, p) * inverse;
    if (u < 0.0f || u > 1.0f) {
        return std::nullopt;
    }
    const glm::vec3 q = glm::cross(s, edge1);
    const float v = glm::dot(direction, q) * inverse;
    if (v < 0.0f || u + v > 1.0f) {
        return std::nullopt;
    }
    const float t = glm::dot(edge2, q) * inverse;
    if (t < 0.0f || t > 1.0f) {
        return std::nullopt;
    }
    return start + direction * t;
}

}  // namespace

Aabb Capsule::bounds() const
{
    Aabb box;
    box.expand(glm::min(base, tip) - glm::vec3(radius));
    box.expand(glm::max(base, tip) + glm::vec3(radius));
    return box;
}

glm::vec3 closestPointOnTriangle(const glm::vec3& point, const Triangle& triangle)
{
    const glm::vec3& a = triangle.a;
    const glm::vec3& b = triangle.b;
    const glm::vec3& c = triangle.c;
    const glm::vec3 ab = b - a;
    const glm::vec3 ac = c - a;
    const glm::vec3 ap = point - a;
    const float d1 = glm::dot(ab, ap);
    const float d2 = glm::dot(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) {
        return a;
    }
    const glm::vec3 bp = point - b;
    const float d3 = glm::dot(ab, bp);
    const float d4 = glm::dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) {
        return b;
    }
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        return a + ab * (d1 / (d1 - d3));
    }
    const glm::vec3 cp = point - c;
    const float d5 = glm::dot(ab, cp);
    const float d6 = glm::dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) {
        return c;
    }
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        return a + ac * (d2 / (d2 - d6));
    }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f) {
        return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    }
    const float denominator = 1.0f / (va + vb + vc);
    return a + ab * (vb * denominator) + ac * (vc * denominator);
}

SegmentTriangleClosest closestPoints(const glm::vec3& segmentStart, const glm::vec3& segmentEnd,
                                     const Triangle& triangle)
{
    if (const std::optional<glm::vec3> hit = segmentHit(segmentStart, segmentEnd, triangle)) {
        return {*hit, *hit};
    }
    const std::array<PointPair, 5> candidates{
        PointPair{segmentStart, closestPointOnTriangle(segmentStart, triangle)},
        PointPair{segmentEnd, closestPointOnTriangle(segmentEnd, triangle)},
        closestOnSegments(segmentStart, segmentEnd, triangle.a, triangle.b),
        closestOnSegments(segmentStart, segmentEnd, triangle.b, triangle.c),
        closestOnSegments(segmentStart, segmentEnd, triangle.c, triangle.a),
    };
    const PointPair* nearest = candidates.data();
    for (const PointPair& candidate : candidates) {
        if (candidate.distanceSquared() < nearest->distanceSquared()) {
            nearest = &candidate;
        }
    }
    return {nearest->first, nearest->second};
}
