#include "exhibition/exhibits/PartTween.h"

#include "TestFramework.h"

#include <vector>

namespace {

constexpr double kEpsilon = 1e-5;

PartMove upByTwoMeters(std::size_t index)
{
    PartMove move;
    move.index = index;
    move.target.position = glm::vec3(0.0f, 2.0f, 0.0f);
    return move;
}

}  // namespace

TEST_CASE(partTweenStartsIdle)
{
    PartTween tween;
    CHECK(!tween.isRunning());
    CHECK(tween.update(1.0f).empty());
}

TEST_CASE(partTweenEasesHalfwayAtHalfTime)
{
    PartTween tween;
    tween.start({upByTwoMeters(3)});
    const std::vector<PartPose> poses = tween.update(kPartTweenSeconds * 0.5f);
    CHECK(poses.size() == 1);
    CHECK(poses[0].index == 3);
    CHECK_NEAR(poses[0].transform.position.y, 1.0, kEpsilon);
    CHECK(tween.isRunning());
}

TEST_CASE(partTweenEndsExactlyOnTargetAndStops)
{
    PartTween tween;
    tween.start({upByTwoMeters(0), upByTwoMeters(1)});
    const std::vector<PartPose> poses = tween.update(kPartTweenSeconds * 2.0f);
    CHECK(poses.size() == 2);
    CHECK_NEAR(poses[1].transform.position.y, 2.0, kEpsilon);
    CHECK(!tween.isRunning());
}

TEST_CASE(partTweenRestartsFromZeroTime)
{
    PartTween tween;
    tween.start({upByTwoMeters(0)});
    tween.update(kPartTweenSeconds * 0.9f);
    tween.start({upByTwoMeters(0)});
    const std::vector<PartPose> poses = tween.update(kPartTweenSeconds * 0.5f);
    CHECK_NEAR(poses[0].transform.position.y, 1.0, kEpsilon);
}
