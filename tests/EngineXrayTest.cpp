#include "exhibition/exhibits/EngineXray.h"

#include "TestFramework.h"

namespace {

constexpr double kEpsilon = 1e-5;

}  // namespace

TEST_CASE(engineShellIsOnlyTheCasingParts)
{
    CHECK(isEngineShell("cylinder_block"));
    CHECK(isEngineShell("cylinder_head"));
    CHECK(isEngineShell("head_cap"));
    CHECK(isEngineShell("oil_pan"));
    CHECK(!isEngineShell("piston_assembly"));
    CHECK(!isEngineShell("crankshaft"));
    CHECK(!isEngineShell("camshaft"));
    CHECK(!isEngineShell("valve"));
    CHECK(!isEngineShell("intake_manifold"));
}

TEST_CASE(xrayFadeStartsOffAndReachesFullAfterFadeTime)
{
    XrayFade fade;
    CHECK_NEAR(fade.amount(), 0.0, kEpsilon);
    fade.setEnabled(true);
    fade.update(kXrayFadeSeconds * 0.5f);
    CHECK_NEAR(fade.amount(), 0.5, kEpsilon);
    fade.update(kXrayFadeSeconds);
    CHECK_NEAR(fade.amount(), 1.0, kEpsilon);
}

TEST_CASE(xrayFadeEasesInAndOut)
{
    XrayFade fade;
    fade.setEnabled(true);
    fade.update(kXrayFadeSeconds * 0.1f);
    CHECK(fade.amount() < 0.1f);
    fade.update(kXrayFadeSeconds * 0.8f);
    CHECK(fade.amount() > 0.9f);
}

TEST_CASE(xrayFadeReversesFromWhereItIsWithoutJumping)
{
    XrayFade fade;
    fade.setEnabled(true);
    fade.update(kXrayFadeSeconds * 0.3f);
    const float before = fade.amount();
    fade.setEnabled(false);
    fade.update(0.0f);
    CHECK_NEAR(fade.amount(), before, kEpsilon);
    fade.update(kXrayFadeSeconds * 0.1f);
    CHECK(fade.amount() < before);
    fade.update(kXrayFadeSeconds);
    CHECK_NEAR(fade.amount(), 0.0, kEpsilon);
}

TEST_CASE(xrayFadeIgnoresNegativeTime)
{
    XrayFade fade;
    fade.setEnabled(true);
    fade.update(-1.0f);
    CHECK_NEAR(fade.amount(), 0.0, kEpsilon);
}
