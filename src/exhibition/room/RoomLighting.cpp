#include "exhibition/room/RoomLighting.h"

#include "exhibition/room/ExhibitionRoom.h"

#include <glm/geometric.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

constexpr float kTwoPi = 6.28318530718f;

// 밝기는 "빛에 수직인 흰 면이 이만큼 밝아진다" 단위다 (Lighting.h). 예전 방향광은 2.5 였다.

// 방향광: 실내라 태양광은 끈다. 매끈한 금속은 약한 방향광도 한 점에 모아 반사해, 스포트라이트 밖에서도
//         반짝여 보이기 때문이다. 필요하면 값만 올리면 되도록 구조는 남겨 둔다.
// 앰비언트: 금속에는 이 하늘·바닥 색이 그대로 비친다. 실내의 어두운 주변처럼 낮추고, 하늘과 바닥 차이도 줄여
//           매끈한 금속에 비치는 하늘·바닥 경계선이 반짝이는 줄처럼 보이지 않게 한다.
//           스포트라이트가 닿지 않는 바닥이 완전히 까맣지는 않을 만큼만 남긴다.
constexpr float kIndoorDirectionalIntensity = 0.0f;
constexpr glm::vec3 kIndoorAmbientSkyColor{0.42f, 0.43f, 0.46f};
constexpr glm::vec3 kIndoorAmbientGroundColor{0.30f, 0.29f, 0.28f};

constexpr float kLightBelowStageTopMeters =
    4.0f;  // 조명을 다는 높이: 전시관 모델 꼭대기에서 이만큼 아래 (천장 안쪽)
constexpr float kSpotTargetDistanceRatio =
    0.5f;  // 비추는 곳까지 거리 / 영향 거리. 영향 거리는 거리의 2 배로 둔다
// 영향 거리의 절반 거리에서 감쇠 창 (1 - 0.5⁴)² 만큼 어두워지므로, 그만큼 세기를 미리 올린다 (pbr.frag distanceFalloff).
constexpr float kSpotTargetWindow = (1.0f - 0.0625f) * (1.0f - 0.0625f);
constexpr float kSpotSoftness = 0.7f;  // 안쪽 원뿔 각 / 바깥쪽 원뿔 각. 작을수록 경계가 넓게 번진다

// 받침대 스포트라이트: 따뜻한 할로겐 색. 받침대 중심 바로 위에 달아 받침대 정중앙을 수직으로 비춘다.
constexpr glm::vec3 kSpotLightColor{1.0f, 0.92f, 0.80f};
constexpr float kSpotBrightness = 3.0f;                // 부품 위치에서의 밝기
constexpr float kPartsSpotAimAboveStandMeters = 1.5f;  // 받침대 윗면에서 이만큼 위(부품 가운데쯤)를 겨눈다
// 겨눈 높이에서 빛이 닿는 원의 반지름. 가장 긴 부품(크랭크축, 중심에서 끝까지 약 3.4 m)이
// 최대 밝기 영역(반지름 × kSpotSoftness ≈ 4.2 m) 안에 들어가게 한다.
constexpr float kPartsSpotRadiusMeters = 6.0f;
constexpr float kEngineSpotAimAboveStandMeters = 2.0f;
constexpr float kEngineSpotRadiusMeters = 9.0f;  // 엔진 받침대 반지름 약 6 m 를 최대 밝기 영역에 담는다

// 천장 조명(형광등 흉내): 가운데 하나와 그 둘레 원 위에 몇 개, 모두 아래를 향한 넓은 원뿔.
// 바깥쪽 원뿔 각이 90° 보다 작아 천장과 벽 윗부분은 밝히지 않는다.
constexpr glm::vec3 kCeilingLightColor{0.95f, 0.97f, 1.0f};
// 바로 아래 바닥에서의 밝기 (여러 개가 겹쳐 실제로는 0.25 ~ 0.7). 앰비언트를 낮춘 만큼 바닥 밝기를 여기서 채운다.
constexpr float kCeilingLightBrightness = 0.15f;
constexpr std::size_t kCeilingRingLightCount = 6;
constexpr float kCeilingRingRadiusMeters = 35.0f;
constexpr float kCeilingInnerConeRadians = 0.5236f;  // 30°
constexpr float kCeilingOuterConeRadians = 1.2217f;  // 70°
constexpr float kCeilingRangePerHeight = 2.2f;       // 영향 거리 / 조명 높이. 전시관 벽 쪽 바닥까지 닿게 한다
// 천장 조명은 넓은 형광등 패널로 본다. 이웃 조명(35 m 간격)과 거의 이어질 만큼 크게 잡아, 매끈한 금속에
// 작은 점으로 반짝이지 않고 넓고 흐린 빛으로 비치게 한다.
constexpr float kCeilingLightSourceRadiusMeters = 25.0f;
constexpr float kSpotLightSourceRadiusMeters =
    0.3f;  // 스포트라이트 등기구 크기. 금속에 또렷한 하이라이트를 남긴다

// position 에서 target 을 비추는 스포트라이트. target 에서 밝기가 brightness, 빛이 닿는 원의 반지름이
// radiusMeters 가 되도록 세기와 원뿔 각을 정한다.
LocalLight aimedSpotLight(const glm::vec3& position, const glm::vec3& target, float brightness,
                          float radiusMeters)
{
    const glm::vec3 toTarget = target - position;
    const float distance = glm::length(toTarget);
    LocalLight light;
    light.position = position;
    light.direction = toTarget;
    light.color = kSpotLightColor;
    light.intensity = brightness * distance * distance / kSpotTargetWindow;
    light.rangeMeters = distance / kSpotTargetDistanceRatio;
    light.outerConeRadians = std::atan(radiusMeters / distance);
    light.innerConeRadians = light.outerConeRadians * kSpotSoftness;
    light.sourceRadiusMeters = kSpotLightSourceRadiusMeters;
    light.castsShadow = true;  // 받침대 위 부품의 그림자가 받침대 윗면에 떨어진다
    return light;
}

LocalLight ceilingLight(const glm::vec2& positionXZ, float heightMeters)
{
    LocalLight light;
    light.position = glm::vec3(positionXZ.x, heightMeters, positionXZ.y);
    light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    light.color = kCeilingLightColor;
    light.intensity = kCeilingLightBrightness * heightMeters * heightMeters;
    light.rangeMeters = heightMeters * kCeilingRangePerHeight;
    light.innerConeRadians = kCeilingInnerConeRadians;
    light.outerConeRadians = kCeilingOuterConeRadians;
    light.sourceRadiusMeters = kCeilingLightSourceRadiusMeters;
    return light;
}

}  // namespace

Lighting roomLighting(float ceilingMeters, float partsStandTopMeters, float engineStandTopMeters)
{
    Lighting lighting;
    lighting.directional.intensity = kIndoorDirectionalIntensity;
    lighting.ambientSkyColor = kIndoorAmbientSkyColor;
    lighting.ambientGroundColor = kIndoorAmbientGroundColor;

    const float lightHeight = ceilingMeters - kLightBelowStageTopMeters;
    std::vector<LocalLight>& lights = lighting.localLights;

    for (std::size_t i = 0; i < kPartsStandCount; ++i) {
        const glm::vec2 standXZ = partsStandPositionXZ(i);
        const glm::vec3 target(standXZ.x, partsStandTopMeters + kPartsSpotAimAboveStandMeters, standXZ.y);
        lights.push_back(aimedSpotLight(glm::vec3(standXZ.x, lightHeight, standXZ.y), target, kSpotBrightness,
                                        kPartsSpotRadiusMeters));
    }
    lights.push_back(
        aimedSpotLight(glm::vec3(0.0f, lightHeight, 0.0f),
                       glm::vec3(0.0f, engineStandTopMeters + kEngineSpotAimAboveStandMeters, 0.0f),
                       kSpotBrightness, kEngineSpotRadiusMeters));

    lights.push_back(ceilingLight(glm::vec2(0.0f), lightHeight));
    for (std::size_t i = 0; i < kCeilingRingLightCount; ++i) {
        const float angle = kTwoPi * static_cast<float>(i) / static_cast<float>(kCeilingRingLightCount);
        lights.push_back(ceilingLight(kCeilingRingRadiusMeters * glm::vec2(std::sin(angle), std::cos(angle)),
                                      lightHeight));
    }
    assert(lights.size() <= kMaxLocalLights);
    return lighting;
}
