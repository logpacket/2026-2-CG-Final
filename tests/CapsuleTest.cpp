#include "core/math/Capsule.h"

#include "TestFramework.h"

#include <glm/geometric.hpp>

namespace {

constexpr double kEpsilon = 1e-5;

const Triangle kFloorTriangle{glm::vec3(0.0f), glm::vec3(2.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -2.0f)};

}  // namespace

TEST_CASE(pointAboveTriangleProjectsOntoFace)
{
    CHECK_VEC3_NEAR(closestPointOnTriangle(glm::vec3(0.5f, 3.0f, -0.5f), kFloorTriangle),
                    glm::vec3(0.5f, 0.0f, -0.5f), kEpsilon);
}

TEST_CASE(pointOutsideTriangleSnapsToVertexOrEdge)
{
    CHECK_VEC3_NEAR(closestPointOnTriangle(glm::vec3(-1.0f, 1.0f, 1.0f), kFloorTriangle), glm::vec3(0.0f),
                    kEpsilon);
    CHECK_VEC3_NEAR(closestPointOnTriangle(glm::vec3(1.0f, 0.0f, 1.0f), kFloorTriangle),
                    glm::vec3(1.0f, 0.0f, 0.0f), kEpsilon);
    CHECK_VEC3_NEAR(closestPointOnTriangle(glm::vec3(2.0f, 0.0f, -2.0f), kFloorTriangle),
                    glm::vec3(1.0f, 0.0f, -1.0f), kEpsilon);
}

TEST_CASE(segmentPiercingTriangleTouchesIt)
{
    const SegmentTriangleClosest closest =
        closestPoints(glm::vec3(0.5f, -1.0f, -0.5f), glm::vec3(0.5f, 1.0f, -0.5f), kFloorTriangle);
    CHECK_VEC3_NEAR(closest.onSegment, glm::vec3(0.5f, 0.0f, -0.5f), kEpsilon);
    CHECK_VEC3_NEAR(closest.onTriangle, glm::vec3(0.5f, 0.0f, -0.5f), kEpsilon);
}

TEST_CASE(uprightSegmentBesideTriangleIsClosestAtEdge)
{
    const SegmentTriangleClosest closest =
        closestPoints(glm::vec3(1.0f, -1.0f, 1.0f), glm::vec3(1.0f, 1.0f, 1.0f), kFloorTriangle);
    CHECK_VEC3_NEAR(closest.onSegment, glm::vec3(1.0f, 0.0f, 1.0f), kEpsilon);
    CHECK_VEC3_NEAR(closest.onTriangle, glm::vec3(1.0f, 0.0f, 0.0f), kEpsilon);
}

TEST_CASE(segmentAboveTriangleIsClosestAtLowerEnd)
{
    const SegmentTriangleClosest closest =
        closestPoints(glm::vec3(0.5f, 1.0f, -0.5f), glm::vec3(0.5f, 3.0f, -0.5f), kFloorTriangle);
    CHECK_NEAR(glm::length(closest.onSegment - closest.onTriangle), 1.0, kEpsilon);
    CHECK_VEC3_NEAR(closest.onTriangle, glm::vec3(0.5f, 0.0f, -0.5f), kEpsilon);
}

TEST_CASE(capsuleBoundsCoverBothEndsAndRadius)
{
    const Capsule capsule{glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 3.0f, 0.0f), 0.5f};
    const Aabb bounds = capsule.bounds();
    CHECK_VEC3_NEAR(bounds.min, glm::vec3(-0.5f, 0.5f, -0.5f), kEpsilon);
    CHECK_VEC3_NEAR(bounds.max, glm::vec3(0.5f, 3.5f, 0.5f), kEpsilon);
}
