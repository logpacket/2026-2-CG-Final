#include "core/math/Triangle.h"

#include "TestFramework.h"

namespace {

constexpr double kEpsilon = 1e-5;
constexpr float kMiss = -1.0f;

// z = 0 평면에 놓인 직각삼각형. x + y <= 1 인 곳을 덮는다.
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
    CHECK_NEAR(intersect(fromFront, kFloorTriangle).value_or(kMiss), 5.0, kEpsilon);
    CHECK_NEAR(intersect(fromBack, kFloorTriangle).value_or(kMiss), 3.0, kEpsilon);
}

TEST_CASE(rayMissesTriangleOutsideBehindOrParallel)
{
    const glm::vec3 down(0.0f, 0.0f, -1.0f);
    CHECK(!intersect(Ray{glm::vec3(0.8f, 0.8f, 5.0f), down}, kFloorTriangle).has_value());  // 빗변 바깥
    CHECK(!intersect(Ray{glm::vec3(0.2f, 0.2f, -5.0f), down}, kFloorTriangle).has_value());
    CHECK(!intersect(Ray{glm::vec3(0.2f, 0.2f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f)}, kFloorTriangle)
               .has_value());
}

TEST_CASE(crossingTrianglesIntersect)
{
    // x = 0.25 평면에 세운 삼각형이 바닥 삼각형을 뚫고 지나간다.
    const Triangle standing{glm::vec3(0.25f, -0.5f, -1.0f), glm::vec3(0.25f, -0.5f, 1.0f),
                            glm::vec3(0.25f, 1.0f, 0.0f)};
    CHECK(intersects(kFloorTriangle, standing));
    CHECK(intersects(standing, kFloorTriangle));
}

TEST_CASE(separatedTrianglesDoNotIntersect)
{
    CHECK(!intersects(kFloorTriangle, shifted(kFloorTriangle, glm::vec3(0.0f, 0.0f, 2.0f))));
    // 같은 평면을 지나지만 바닥 삼각형보다 위쪽(y)에 있다.
    const Triangle above{glm::vec3(0.25f, 2.0f, -1.0f), glm::vec3(0.25f, 2.0f, 1.0f),
                         glm::vec3(0.25f, 3.0f, 0.0f)};
    CHECK(!intersects(kFloorTriangle, above));
}

TEST_CASE(coplanarTrianglesUseInPlaneAxes)
{
    CHECK(intersects(kFloorTriangle, shifted(kFloorTriangle, glm::vec3(0.2f, 0.2f, 0.0f))));
    CHECK(!intersects(kFloorTriangle, shifted(kFloorTriangle, glm::vec3(2.0f, 2.0f, 0.0f))));
    // 빗변 너머에 있어 x, y 축으로는 겹쳐 보이지만, 빗변에 수직인 축이 둘을 가른다.
    const Triangle beyondHypotenuse{glm::vec3(0.8f, 0.8f, 0.0f), glm::vec3(1.5f, 0.8f, 0.0f),
                                    glm::vec3(0.8f, 1.5f, 0.0f)};
    CHECK(!intersects(kFloorTriangle, beyondHypotenuse));
}
