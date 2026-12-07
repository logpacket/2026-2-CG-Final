#include "engine/scene/Transform.h"

#include "core/math/Aabb.h"
#include "TestFramework.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/vec4.hpp>

namespace {

constexpr double kEpsilon = 1e-5;
constexpr float kQuarterTurnRadians = 1.5707963f;

glm::vec3 apply(const glm::mat4& matrix, const glm::vec3& point)
{
    return glm::vec3(matrix * glm::vec4(point, 1.0f));
}

Aabb boxFrom(const glm::vec3& min, const glm::vec3& max)
{
    Aabb box;
    box.expand(min);
    box.expand(max);
    return box;
}

}  // namespace

TEST_CASE(defaultTransformIsIdentity)
{
    const Transform transform;
    CHECK_VEC3_NEAR(apply(transform.matrix(), glm::vec3(1.0f, 2.0f, 3.0f)), glm::vec3(1.0f, 2.0f, 3.0f),
                    kEpsilon);
}

TEST_CASE(matrixScalesThenRotatesThenTranslates)
{
    Transform transform;
    transform.scale = glm::vec3(2.0f);
    transform.rotation = glm::angleAxis(kQuarterTurnRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    transform.position = glm::vec3(1.0f, 2.0f, 3.0f);
    CHECK_VEC3_NEAR(apply(transform.matrix(), glm::vec3(1.0f, 0.0f, 0.0f)), glm::vec3(1.0f, 2.0f, 1.0f),
                    kEpsilon);
}

TEST_CASE(placedOnFloorPutsLowestPointOnFloorAtRequestedSpot)
{
    const Aabb local = boxFrom(glm::vec3(4.0f, 2.0f, -1.0f), glm::vec3(6.0f, 5.0f, 1.0f));
    const Transform transform = placedOnFloor(Transform{}, local, glm::vec2(-3.0f, 7.0f));

    const Aabb placed = local.transformed(transform.matrix());
    CHECK_NEAR(placed.min.y, 0.0, kEpsilon);
    CHECK_NEAR(placed.center().x, -3.0, kEpsilon);
    CHECK_NEAR(placed.center().z, 7.0, kEpsilon);
}

TEST_CASE(placedOnFloorKeepsRotationAndScale)
{
    const Aabb local = boxFrom(glm::vec3(-2.0f, -0.5f, -0.5f), glm::vec3(2.0f, 0.5f, 0.5f));
    Transform standing;
    standing.rotation = glm::angleAxis(kQuarterTurnRadians, glm::vec3(0.0f, 0.0f, 1.0f));
    standing.scale = glm::vec3(0.5f);
    const Transform transform = placedOnFloor(standing, local, glm::vec2(0.0f));

    const Aabb placed = local.transformed(transform.matrix());
    CHECK_NEAR(placed.min.y, 0.0, kEpsilon);
    CHECK_NEAR(placed.max.y, 2.0, kEpsilon);
    CHECK_VEC3_NEAR(transform.scale, glm::vec3(0.5f), kEpsilon);
    CHECK_NEAR(glm::dot(transform.rotation, standing.rotation), 1.0, kEpsilon);
}

TEST_CASE(placedOnFloorWithEmptyBoundsUsesFloorSpot)
{
    const Transform transform = placedOnFloor(Transform{}, Aabb{}, glm::vec2(2.0f, -1.0f));
    CHECK_VEC3_NEAR(transform.position, glm::vec3(2.0f, 0.0f, -1.0f), kEpsilon);
}

TEST_CASE(composeTransformsCombinesTranslation)
{
    Transform parent;
    parent.position = glm::vec3(3.0f, 2.0f, 1.0f);

    Transform local;
    local.position = glm::vec3(1.0f, 2.0f, 3.0f);

    const Transform result = composeTransforms(parent, local);

    CHECK_VEC3_NEAR(result.position, glm::vec3(4.0f, 4.0f, 4.0f), kEpsilon);
}

TEST_CASE(composeTransformsAppliesParentRotation)
{
    Transform parent;
    parent.rotation = glm::angleAxis(kQuarterTurnRadians, glm::vec3(0.0f, 1.0f, 0.0f));

    Transform local;
    local.position = glm::vec3(1.0f, 0.0f, 0.0f);

    const Transform result = composeTransforms(parent, local);

    CHECK_VEC3_NEAR(result.position, glm::vec3(0.0f, 0.0f, -1.0f), kEpsilon);
    CHECK_NEAR(glm::dot(result.rotation, parent.rotation), 1.0, kEpsilon);
}

TEST_CASE(composeTransformsMatchesMatrixMultiplication)
{
    Transform parent;
    parent.position = glm::vec3(1.0f, 2.0f, 3.0f);
    parent.rotation = glm::angleAxis(kQuarterTurnRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    parent.scale = glm::vec3(2.0f);

    Transform local;
    local.position = glm::vec3(1.0f, 0.0f, 0.0f);
    local.rotation = glm::angleAxis(kQuarterTurnRadians, glm::vec3(1.0f, 0.0f, 0.0f));
    local.scale = glm::vec3(0.5f);

    const Transform result = composeTransforms(parent, local);
    const glm::mat4 expected = parent.matrix() * local.matrix();

    const glm::vec3 point(1.0f, 2.0f, 3.0f);

    CHECK_VEC3_NEAR(result.position, glm::vec3(1.0f, 2.0f, 1.0f), kEpsilon);
    CHECK_VEC3_NEAR(result.scale, glm::vec3(1.0f), kEpsilon);
    CHECK_VEC3_NEAR(apply(result.matrix(), point), apply(expected, point), kEpsilon);
}