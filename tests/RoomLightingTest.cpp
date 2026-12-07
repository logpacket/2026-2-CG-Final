#include "exhibition/room/RoomLighting.h"

#include "exhibition/room/ExhibitionRoom.h"
#include "TestFramework.h"

namespace {

constexpr double kEpsilon = 1e-4;
constexpr float kCeilingMeters = 40.0f;
constexpr float kPartsStandTopMeters = 5.0f;
constexpr float kEngineStandTopMeters = 6.0f;

}  // namespace

TEST_CASE(roomLightingFitsShaderLightLimit)
{
    const Lighting lighting = roomLighting(kCeilingMeters, kPartsStandTopMeters, kEngineStandTopMeters);
    CHECK(!lighting.localLights.empty());
    CHECK(lighting.localLights.size() <= kMaxLocalLights);
}

TEST_CASE(roomLightingHangsEveryLightAtOneHeightAndShinesDown)
{
    const Lighting lighting = roomLighting(kCeilingMeters, kPartsStandTopMeters, kEngineStandTopMeters);
    const float height = lighting.localLights.front().position.y;
    CHECK(height < kCeilingMeters);
    for (const LocalLight& light : lighting.localLights) {
        CHECK_NEAR(light.position.y, height, kEpsilon);
        CHECK(light.direction.y < 0.0f);
    }
}

TEST_CASE(roomLightingPutsOneSpotAbovePartsStand)
{
    const Lighting lighting = roomLighting(kCeilingMeters, kPartsStandTopMeters, kEngineStandTopMeters);
    const glm::vec2 stand = partsStandPositionXZ(0);
    const LocalLight& spot = lighting.localLights.front();
    CHECK_NEAR(spot.position.x, stand.x, kEpsilon);
    CHECK_NEAR(spot.position.z, stand.y, kEpsilon);
    CHECK(spot.castsShadow);
}
