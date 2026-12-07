#include "engine/interaction/CameraCollision.h"

#include "core/geometry/Primitives.h"
#include "TestFramework.h"

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <vector>

namespace {

constexpr double kEpsilon = 0.01;
constexpr float kEyeHeight = 7.5f;
const CameraBody kBody{};

SceneObject placedAt(const Bvh& bvh, const glm::vec3& position)
{
    SceneObject object;
    object.bvh = &bvh;
    object.localBounds = bvh.bounds();
    object.transform.position = position;
    return object;
}

glm::vec3 eyeAt(float x, float z)
{
    return {x, kEyeHeight, z};
}

}  // namespace

TEST_CASE(cameraWithoutObstaclesWalksToTargetAtSameHeight)
{
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), glm::vec3(3.0f, 2.0f, -4.0f), kBody, {});
    CHECK_VEC3_NEAR(result, eyeAt(3.0f, -4.0f), kEpsilon);
}

TEST_CASE(cameraStopsAtWallKeepingItsRadius)
{
    const Bvh wallShape(makeBox(glm::vec3(0.2f, 20.0f, 20.0f)));
    const SceneObject wall = placedAt(wallShape, glm::vec3(3.0f, 5.0f, 0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(6.0f, 0.0f), kBody, {&wall});
    CHECK_NEAR(result.x, 2.9 - kBody.radiusMeters, kEpsilon);
    CHECK_NEAR(result.z, 0.0, kEpsilon);
}

TEST_CASE(cameraSlidesAlongWallWhenHittingItAtAnAngle)
{
    const Bvh wallShape(makeBox(glm::vec3(0.2f, 20.0f, 20.0f)));
    const SceneObject wall = placedAt(wallShape, glm::vec3(3.0f, 5.0f, 0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(5.0f, -5.0f), kBody, {&wall});
    CHECK_NEAR(result.x, 2.9 - kBody.radiusMeters, kEpsilon);
    CHECK_NEAR(result.z, -5.0, kEpsilon);
}

TEST_CASE(fastMoveDoesNotSkipThroughThinWall)
{
    const Bvh wallShape(makeBox(glm::vec3(0.02f, 20.0f, 20.0f)));
    const SceneObject wall = placedAt(wallShape, glm::vec3(3.0f, 5.0f, 0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(30.0f, 1.0f), kBody, {&wall});
    CHECK(result.x < 3.0f - kBody.radiusMeters);
}

TEST_CASE(standLowerThanEyeStillBlocksTheBody)
{
    const Bvh standShape(makeBox(glm::vec3(2.0f, 1.0f, 2.0f)));
    const SceneObject stand = placedAt(standShape, glm::vec3(3.0f, 0.5f, 0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(6.0f, 0.0f), kBody, {&stand});
    CHECK_NEAR(result.x, 2.0 - kBody.radiusMeters, kEpsilon);
}

TEST_CASE(floorAndThingsAboveTheHeadDoNotBlock)
{
    const Bvh plateShape(makeBox(glm::vec3(40.0f, 0.2f, 40.0f)));
    const SceneObject floor = placedAt(plateShape, glm::vec3(0.0f, -0.1f, 0.0f));
    const SceneObject ceiling = placedAt(plateShape, glm::vec3(0.0f, kEyeHeight + 1.0f, 0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(5.0f, 5.0f), kBody, {&floor, &ceiling});
    CHECK_VEC3_NEAR(result, eyeAt(5.0f, 5.0f), kEpsilon);
}

TEST_CASE(cameraInsideObjectCanWalkOut)
{
    const Bvh boxShape(makeBox(glm::vec3(4.0f, 20.0f, 4.0f)));
    const SceneObject box = placedAt(boxShape, glm::vec3(0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(5.0f, 0.0f), kBody, {&box});
    CHECK(result.x >= 5.0f);
    CHECK_NEAR(result.z, 0.0, kEpsilon);
}

TEST_CASE(cameraStaysOutOfCorner)
{
    const Bvh wallShape(makeBox(glm::vec3(0.2f, 20.0f, 20.0f)));
    SceneObject eastWall = placedAt(wallShape, glm::vec3(3.0f, 5.0f, 0.0f));
    SceneObject northWall = placedAt(wallShape, glm::vec3(0.0f, 5.0f, -3.0f));
    northWall.transform.rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::vec3 result =
        moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(6.0f, -6.0f), kBody, {&eastWall, &northWall});
    CHECK_NEAR(result.x, 2.9 - kBody.radiusMeters, kEpsilon);
    CHECK_NEAR(result.z, -2.9 + kBody.radiusMeters, kEpsilon);
}

TEST_CASE(collisionFollowsObstacleTransform)
{
    const Bvh partShape(makeBox(glm::vec3(1.0f, 20.0f, 1.0f)));
    SceneObject part = placedAt(partShape, glm::vec3(3.0f, 0.0f, 0.0f));
    CHECK(moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(6.0f, 0.0f), kBody, {&part}).x < 3.0f);

    part.transform.position.z = 10.0f;
    CHECK_VEC3_NEAR(moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(6.0f, 0.0f), kBody, {&part}), eyeAt(6.0f, 0.0f),
                    kEpsilon);

    part.transform.position.z = 0.0f;
    part.transform.scale = glm::vec3(4.0f, 1.0f, 1.0f);
    CHECK_NEAR(moveCameraBody(eyeAt(-6.0f, 0.0f), eyeAt(3.0f, 0.0f), kBody, {&part}).x,
               3.0 - 2.0 - kBody.radiusMeters, kEpsilon);
}

TEST_CASE(circleCollidersAndMeshesBlockTogether)
{
    CircleColliders circles;
    circles.obstacles = {{glm::vec2(0.0f, -3.0f), 1.0f}};
    CHECK(moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(0.0f, -6.0f), kBody, {}, circles).z > -3.0f + 1.0f);

    const Bvh wallShape(makeBox(glm::vec3(0.2f, 20.0f, 20.0f)));
    const SceneObject wall = placedAt(wallShape, glm::vec3(3.0f, 5.0f, 0.0f));
    const glm::vec3 result = moveCameraBody(eyeAt(0.0f, 0.0f), eyeAt(6.0f, -6.0f), kBody, {&wall}, circles);
    CHECK(result.x < 2.9f - kBody.radiusMeters + 0.01f);
    CHECK(glm::length(glm::vec2(result.x, result.z) - glm::vec2(0.0f, -3.0f)) >
          1.0f + kBody.radiusMeters - 0.01f);
}

TEST_CASE(bodyWedgedBetweenCircleAndMeshDoesNotPassEither)
{
    CircleColliders circles;
    circles.obstacles = {{glm::vec2(0.0f, -3.0f), 2.0f}};
    const Bvh wallShape(makeBox(glm::vec3(0.2f, 20.0f, 20.0f)));
    const SceneObject wall = placedAt(wallShape, glm::vec3(2.6f, 5.0f, 0.0f));
    glm::vec3 eye = eyeAt(1.8f, 0.0f);
    for (int frame = 0; frame < 30; ++frame) {
        eye = moveCameraBody(eye, eye + glm::vec3(0.0f, 0.0f, -0.6f), kBody, {&wall}, circles);
        CHECK(eye.x < 2.5f);
        CHECK(glm::length(glm::vec2(eye.x, eye.z) - glm::vec2(0.0f, -3.0f)) >
              2.0f + kBody.radiusMeters - 0.05f);
    }
}
