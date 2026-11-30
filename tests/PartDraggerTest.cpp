#include "engine/interaction/PartDragger.h"

#include "TestFramework.h"

namespace {

constexpr double kEpsilon = 1e-4;

// 위에서 곧장 내려다보며 (x, ?, z) 를 지나는 광선
Ray rayDownThrough(float x, float z)
{
    return Ray{glm::vec3(x, 10.0f, z), glm::vec3(0.0f, -1.0f, 0.0f)};
}

}  // namespace

TEST_CASE(nothingGrabbedMeansNoDrag)
{
    const PartDragger dragger;
    CHECK(!dragger.grabbedIndex().has_value());
    CHECK(!dragger.dragTo(rayDownThrough(1.0f, 1.0f)).has_value());
}

TEST_CASE(draggedPartKeepsGrabOffsetAndHeight)
{
    PartDragger dragger;
    // 위치가 (2, 0, 0) 인 부품의 (2.5, 1, 0) 을 집었다.
    dragger.grab(3, glm::vec3(2.5f, 1.0f, 0.0f), glm::vec3(2.0f, 0.0f, 0.0f));
    CHECK(dragger.grabbedIndex() == std::optional<std::size_t>(3));

    const std::optional<glm::vec3> position = dragger.dragTo(rayDownThrough(5.0f, -2.0f));
    CHECK(position.has_value());
    CHECK_VEC3_NEAR(position.value_or(glm::vec3(-1.0f)), glm::vec3(4.5f, 0.0f, -2.0f), kEpsilon);
}

TEST_CASE(rayAboveHorizonDoesNotMovePart)
{
    PartDragger dragger;
    dragger.grab(0, glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f));
    const Ray upward{glm::vec3(0.0f, 5.0f, 5.0f), glm::vec3(0.0f, 0.2f, -1.0f)};
    CHECK(!dragger.dragTo(upward).has_value());
}

TEST_CASE(releaseStopsDragging)
{
    PartDragger dragger;
    dragger.grab(1, glm::vec3(0.0f), glm::vec3(0.0f));
    dragger.release();
    CHECK(!dragger.grabbedIndex().has_value());
    CHECK(!dragger.dragTo(rayDownThrough(1.0f, 1.0f)).has_value());
}
