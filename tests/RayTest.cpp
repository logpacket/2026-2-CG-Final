#include "core/math/Ray.h"

#include "TestFramework.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/matrix.hpp>

#include <cmath>

namespace {

constexpr double kEpsilon = 1e-4;
constexpr float kMiss = -1.0f;  // 교차가 없을 때 대신 비교할 값. 기대값과 달라서 CHECK 가 실패한다

Aabb boxFrom(const glm::vec3& min, const glm::vec3& max)
{
    Aabb box;
    box.expand(min);
    box.expand(max);
    return box;
}

const Aabb kUnitBox = boxFrom(glm::vec3(-1.0f), glm::vec3(1.0f));

}  // namespace

TEST_CASE(windowCornersMapToNdcCorners)
{
    const glm::vec2 size(800.0f, 600.0f);
    CHECK_VEC3_NEAR(glm::vec3(windowToNdc(glm::vec2(0.0f), size), 0.0f), glm::vec3(-1.0f, 1.0f, 0.0f),
                    kEpsilon);
    CHECK_VEC3_NEAR(glm::vec3(windowToNdc(size, size), 0.0f), glm::vec3(1.0f, -1.0f, 0.0f), kEpsilon);
    CHECK_VEC3_NEAR(glm::vec3(windowToNdc(size * 0.5f, size), 0.0f), glm::vec3(0.0f), kEpsilon);
}

TEST_CASE(rayThroughScreenCenterFollowsCameraDirection)
{
    const glm::mat4 view =
        glm::lookAt(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 projection = glm::perspective(0.8f, 1.5f, 0.1f, 100.0f);
    const Ray ray = rayThroughNdc(glm::vec2(0.0f), glm::inverse(projection * view));
    CHECK_VEC3_NEAR(ray.direction, glm::vec3(0.0f, 0.0f, -1.0f), kEpsilon);
    CHECK_VEC3_NEAR(ray.origin, glm::vec3(0.0f, 0.0f, 4.9f), kEpsilon);  // near 평면은 카메라 0.1 m 앞
}

TEST_CASE(rayHitsBoxAtNearestFace)
{
    const Ray ray{glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f)};
    CHECK_NEAR(intersect(ray, kUnitBox).value_or(kMiss), 4.0, kEpsilon);
}

TEST_CASE(rayStartingInsideBoxHitsAtZero)
{
    const Ray ray{glm::vec3(0.5f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)};
    CHECK_NEAR(intersect(ray, kUnitBox).value_or(kMiss), 0.0, kEpsilon);
}

TEST_CASE(rayMissingBoxReturnsNothing)
{
    const glm::vec3 forward(0.0f, 0.0f, -1.0f);
    CHECK(!intersect(Ray{glm::vec3(3.0f, 0.0f, 5.0f), forward}, kUnitBox).has_value());
    // 상자가 뒤쪽에 있다.
    CHECK(!intersect(Ray{glm::vec3(0.0f, 0.0f, 5.0f), -forward}, kUnitBox).has_value());
    // 한 축과 평행하고 그 축의 범위 밖에 있다.
    CHECK(!intersect(Ray{glm::vec3(0.0f, 2.0f, 5.0f), forward}, kUnitBox).has_value());
    CHECK(!intersect(Ray{glm::vec3(0.0f), forward}, Aabb{}).has_value());
}

TEST_CASE(rayMeetsHorizontalPlaneBelow)
{
    const Ray ray{glm::vec3(0.0f, 5.0f, 0.0f), glm::normalize(glm::vec3(1.0f, -1.0f, 0.0f))};
    const float t = intersectHorizontalPlane(ray, 1.0f).value_or(kMiss);
    CHECK_NEAR(t, 4.0 * std::sqrt(2.0), kEpsilon);
    CHECK_VEC3_NEAR(ray.at(t), glm::vec3(4.0f, 1.0f, 0.0f), kEpsilon);

    CHECK(!intersectHorizontalPlane(ray, 6.0f).has_value());  // 내려다보는데 평면이 위에 있다
    CHECK(!intersectHorizontalPlane(Ray{glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f)}, 1.0f).has_value());
}
