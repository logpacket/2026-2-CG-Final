#include "core/math/Triangle.h"

#include "TestFramework.h"

namespace {

constexpr double kEpsilon = 1e-5;
constexpr float kMiss = -1.0f;

const Triangle kFloorTriangle{glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)};

Triangle shifted(const Triangle& triangle, const glm::vec3& offset)
{
    return {triangle.a + offset, triangle.b + offset, triangle.c + offset};
}

}  // namespace

TEST_CASE(rayHitsTriangleFromEitherSide)
{
    const Ray fromFront{glm::vec3(0.2f, 0.2f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f)};
    const Ray fromBack{glm::vec3(0.2f, 0.2f, -3.0f), glm::vec3(0.0f, 0.0f, 1.0f)};
    CHECK_NEAR(raycast(fromFront, kFloorTriangle).value_or(kMiss), 5.0, kEpsilon);
    CHECK_NEAR(raycast(fromBack, kFloorTriangle).value_or(kMiss), 3.0, kEpsilon);
}

TEST_CASE(rayMissesTriangleOutsideBehindOrParallel)
{
    const glm::vec3 down(0.0f, 0.0f, -1.0f);
    CHECK(!raycast(Ray{glm::vec3(0.8f, 0.8f, 5.0f), down}, kFloorTriangle).has_value());
    CHECK(!raycast(Ray{glm::vec3(0.2f, 0.2f, -5.0f), down}, kFloorTriangle).has_value());
    CHECK(
        !raycast(Ray{glm::vec3(0.2f, 0.2f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f)}, kFloorTriangle).has_value());
}

TEST_CASE(crossingTrianglesIntersect)
{
    const Triangle standing{glm::vec3(0.25f, -0.5f, -1.0f), glm::vec3(0.25f, -0.5f, 1.0f),
                            glm::vec3(0.25f, 1.0f, 0.0f)};
    CHECK(kFloorTriangle.overlaps(standing));
    CHECK(standing.overlaps(kFloorTriangle));
}

TEST_CASE(separatedTrianglesDoNotIntersect)
{
    CHECK(!kFloorTriangle.overlaps(shifted(kFloorTriangle, glm::vec3(0.0f, 0.0f, 2.0f))));
    const Triangle above{glm::vec3(0.25f, 2.0f, -1.0f), glm::vec3(0.25f, 2.0f, 1.0f),
                         glm::vec3(0.25f, 3.0f, 0.0f)};
    CHECK(!kFloorTriangle.overlaps(above));
}

TEST_CASE(coplanarTrianglesUseInPlaneAxes)
{
    CHECK(kFloorTriangle.overlaps(shifted(kFloorTriangle, glm::vec3(0.2f, 0.2f, 0.0f))));
    CHECK(!kFloorTriangle.overlaps(shifted(kFloorTriangle, glm::vec3(2.0f, 2.0f, 0.0f))));
    const Triangle beyondHypotenuse{glm::vec3(0.8f, 0.8f, 0.0f), glm::vec3(1.5f, 0.8f, 0.0f),
                                    glm::vec3(0.8f, 1.5f, 0.0f)};
    CHECK(!kFloorTriangle.overlaps(beyondHypotenuse));
}

TEST_CASE(triangleBoxOverlapUsesTrianglePlaneNotJustBounds)
{
    Aabb box;
    box.expand(glm::vec3(-0.5f));
    box.expand(glm::vec3(0.5f));
    const Triangle crossing{glm::vec3(-2.0f, 0.0f, -2.0f), glm::vec3(2.0f, 0.0f, -2.0f),
                            glm::vec3(0.0f, 0.0f, 2.0f)};
    CHECK(crossing.overlaps(box));

    const Triangle slantedAway{glm::vec3(-5.0f, 5.0f, -5.0f), glm::vec3(5.0f, -5.0f, -5.0f),
                               glm::vec3(5.0f, 5.0f, 5.0f)};
    CHECK(!slantedAway.overlaps(box));

    const Triangle touchingFace{glm::vec3(0.5f, -2.0f, -2.0f), glm::vec3(0.5f, 2.0f, -2.0f),
                                glm::vec3(0.5f, 0.0f, 2.0f)};
    CHECK(touchingFace.overlaps(box));
    CHECK(!touchingFace.overlaps(Aabb{}));
}

TEST_CASE(triangleBoundsWrapAllThreeCorners)
{
    const Triangle triangle{glm::vec3(1.0f, -2.0f, 0.0f), glm::vec3(-1.0f, 3.0f, 0.5f),
                            glm::vec3(0.0f, 0.0f, -4.0f)};
    const Aabb box = triangle.bounds();
    CHECK_NEAR(box.min.x, -1.0, kEpsilon);
    CHECK_NEAR(box.min.y, -2.0, kEpsilon);
    CHECK_NEAR(box.min.z, -4.0, kEpsilon);
    CHECK_NEAR(box.max.x, 1.0, kEpsilon);
    CHECK_NEAR(box.max.y, 3.0, kEpsilon);
    CHECK_NEAR(box.max.z, 0.5, kEpsilon);
}
