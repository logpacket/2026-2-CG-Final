#include "exhibition/room/ExhibitionRoom.h"

#include "core/AssetPath.h"
#include "core/geometry/MeshData.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"
#include "core/math/Aabb.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Transform.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <vector>

namespace {

constexpr float kTwoPi = 6.28318530718f;
constexpr float kFallbackBoxMeters = 1.0f;
constexpr float kUpFacingMinNormalY = 0.99f;  // 이보다 노멀이 위를 향하면 수평으로 위를 향한 면으로 본다
constexpr float kWallMaxNormalY = 0.1f;       // 노멀의 y 가 이보다 작으면 세로로 선 면(벽)으로 본다

// 전시관과 받침대는 전시물이 아니므로 금속이 아닌 재질로 둔다.
constexpr Material kStageMaterial{{0.30f, 0.30f, 0.32f}, 0.0f, 0.80f};

// 받침대: 나무. 나무 텍스처(짙은 갈색)를 밝은 나무색과 섞어, 결은 살리고 전체 톤은 중간 밝기의 원목으로 맞춘다.
// 거칠기는 기름 마감한 원목 정도로 두고, 셰이더가 결의 어두운 줄을 조금 더 거칠게 한다.
constexpr const char* kWoodTexturePath = "shaders/textures/Texturelabs_Wood_189M.ppm";
constexpr glm::vec3 kWoodTint{0.62f, 0.45f, 0.30f};
constexpr float kWoodRoughness = 0.55f;
constexpr float kWoodTextureStrength = 0.80f;
// 텍스처 한 장의 크기. 받침대가 한 장 안에 들어가야 반복 이음매가 보이지 않는다.
constexpr float kPartsStandWoodMeters = 8.0f;    // 부품 받침대: 지름·높이 약 5.5 m
constexpr float kEngineStandWoodMeters = 16.0f;  // 엔진 받침대: 지름 약 12 m

std::optional<Texture> loadTextureOrNone(const std::string& path)
{
    try {
        return Texture(assetPath(path));
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[ExhibitionRoom] %s (drawing without texture)\n", error.what());
        return std::nullopt;
    }
}

MeshData loadMeshOrBox(const std::string& objPath)
{
    try {
        return loadObj(assetPath(objPath));
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[ExhibitionRoom] %s (drawing a box instead)\n", error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
}

// 전시관 벽 안쪽 반지름: 가운데(모델 x·z 중심)를 향한 세로 면 중 가장 먼 꼭짓점까지의 거리.
// 바깥 벽은 바깥을 향하므로 빠진다. 모델을 다시 내보내도 따라간다.
float innerWallRadius(const MeshData& mesh, const Aabb& bounds)
{
    const glm::vec2 center(bounds.center().x, bounds.center().z);
    float radius = 0.0f;
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const glm::vec3& a = mesh.vertices[mesh.indices[i]].position;
        const glm::vec3& b = mesh.vertices[mesh.indices[i + 1]].position;
        const glm::vec3& c = mesh.vertices[mesh.indices[i + 2]].position;
        const glm::vec3 normal = glm::cross(b - a, c - a);
        const float length = glm::length(normal);
        if (length <= 0.0f || std::abs(normal.y / length) > kWallMaxNormalY) {
            continue;
        }
        const glm::vec3 middle = (a + b + c) / 3.0f;
        const glm::vec2 outward = glm::vec2(middle.x, middle.z) - center;
        if (glm::dot(glm::vec2(normal.x, normal.z), outward) >= 0.0f) {
            continue;  // 가운데를 등진 면
        }
        for (const glm::vec3* vertex : {&a, &b, &c}) {
            radius = glm::max(radius, glm::length(glm::vec2(vertex->x, vertex->z) - center));
        }
    }
    return radius;
}

// 원기둥 모양 받침대를 위에서 본 원의 반지름 (모델 크기에서 구한다)
float footprintRadius(const MeshData& mesh)
{
    const glm::vec3 size = computeBounds(mesh).size();
    return glm::max(size.x, size.z) * 0.5f;
}

// 놓인 받침대를 위에서 본 원: 가운데는 월드 경계 상자의 가운데
Circle footprintCircle(const SceneObject& object, float radius)
{
    const glm::vec3 center = worldBounds(object).center();
    return {glm::vec2(center.x, center.z), radius};
}

// 바닥판 윗면의 높이: 모델 아래쪽 절반에 있는, 위를 향한 수평 삼각형 중 가장 높은 것.
// 천장이나 벽 윗면처럼 위쪽 절반에 있는 면은 제외한다. 찾지 못하면 가장 낮은 점을 쓴다.
float floorSurfaceHeight(const MeshData& mesh, const Aabb& bounds)
{
    const float middleY = bounds.center().y;
    float floorY = bounds.min.y;
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const glm::vec3& a = mesh.vertices[mesh.indices[i]].position;
        const glm::vec3& b = mesh.vertices[mesh.indices[i + 1]].position;
        const glm::vec3& c = mesh.vertices[mesh.indices[i + 2]].position;
        const glm::vec3 normal = glm::cross(b - a, c - a);
        const float length = glm::length(normal);
        const float highestY = glm::max(a.y, glm::max(b.y, c.y));
        if (length > 0.0f && normal.y / length > kUpFacingMinNormalY && highestY <= middleY) {
            floorY = glm::max(floorY, highestY);
        }
    }
    return floorY;
}

// ---------------------------------------------------------------- 조명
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

// 모델을 바닥 위 (x, z) 에 y축으로 yawRadians 만큼 돌려 세운다. 가장 낮은 점이 y = 0 에 온다.
SceneObject placedObject(const Mesh& mesh, const Bvh& bvh, const Material& material,
                         const glm::vec2& floorPositionXZ, float yawRadians)
{
    Transform rotated;
    rotated.rotation = glm::angleAxis(yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    const Aabb localBounds = bvh.bounds();
    return {&mesh, &bvh, localBounds, material, placedOnFloor(rotated, localBounds, floorPositionXZ)};
}

// 물체 윗면의 높이 (월드 공간)
float topMeters(const SceneObject& object)
{
    return object.localBounds.transformed(object.transform.matrix()).max.y;
}

void drawObject(Renderer& renderer, const SceneObject& object)
{
    renderer.draw(*object.mesh, object.material, object.transform.matrix());
}

}  // namespace

glm::vec2 partsStandPositionXZ(std::size_t index)
{
    assert(index < kPartsStandCount);
    const float angle = partsStandYawRadians(index);
    return {kPartsStandRingRadiusMeters * std::sin(angle), kPartsStandRingRadiusMeters * std::cos(angle)};
}

float partsStandYawRadians(std::size_t index)
{
    return kTwoPi * static_cast<float>(index) / static_cast<float>(kPartsStandCount);
}

glm::vec3 clampToRoomFloor(const glm::vec3& position)
{
    const glm::vec2 xz(position.x, position.z);
    const float distance = glm::length(xz);
    if (distance <= kRoomFloorRadiusMeters) {
        return position;
    }
    const glm::vec2 clamped = xz * (kRoomFloorRadiusMeters / distance);
    return {clamped.x, position.y, clamped.y};
}

ExhibitionRoom::ExhibitionRoom()
    : ExhibitionRoom(loadMeshOrBox("models/exhibitionStage.obj"), loadMeshOrBox("models/engineStand.obj"),
                     loadMeshOrBox("models/partsStand.obj"))
{}

ExhibitionRoom::ExhibitionRoom(const MeshData& stageData, const MeshData& engineStandData,
                               const MeshData& partsStandData)
    : stageMesh_(stageData), engineStandMesh_(engineStandData), partsStandMesh_(partsStandData),
      stageBvh_(stageData), engineStandBvh_(engineStandData), partsStandBvh_(partsStandData),
      woodTexture_(loadTextureOrNone(kWoodTexturePath))
{
    const Texture* wood = woodTexture_ ? &*woodTexture_ : nullptr;
    const Material engineStandMaterial{
        kWoodTint, 0.0f, kWoodRoughness, wood, kWoodTextureStrength, kEngineStandWoodMeters};
    const Material partsStandMaterial{
        kWoodTint, 0.0f, kWoodRoughness, wood, kWoodTextureStrength, kPartsStandWoodMeters};

    // 전시관: 가장 낮은 점을 바닥에 세운 뒤, 바닥판 두께만큼 내려 바닥판 윗면을 y = 0 에 맞춘다.
    const Aabb stageBounds = computeBounds(stageData);
    stage_ = placedObject(stageMesh_, stageBvh_, kStageMaterial, glm::vec2(0.0f), 0.0f);
    stage_.transform.position.y -= floorSurfaceHeight(stageData, stageBounds) - stageBounds.min.y;

    engineStand_ =
        placedObject(engineStandMesh_, engineStandBvh_, engineStandMaterial, glm::vec2(0.0f), 0.0f);

    partsStands_.reserve(kPartsStandCount);
    for (std::size_t i = 0; i < kPartsStandCount; ++i) {
        partsStands_.push_back(placedObject(partsStandMesh_, partsStandBvh_, partsStandMaterial,
                                            partsStandPositionXZ(i), partsStandYawRadians(i)));
    }

    // 카메라 충돌 원: 위치는 놓인 자리(월드 경계 상자의 가운데), 받침대 반지름은 모델 크기에서 구한다
    const Aabb stageWorld = worldBounds(stage_);
    cameraColliders_.boundary = {glm::vec2(stageWorld.center().x, stageWorld.center().z),
                                 innerWallRadius(stageData, stageBounds)};
    const float partsStandRadius = footprintRadius(partsStandData);
    for (const SceneObject& partsStand : partsStands_) {
        cameraColliders_.obstacles.push_back(footprintCircle(partsStand, partsStandRadius));
    }
    cameraColliders_.obstacles.push_back(footprintCircle(engineStand_, footprintRadius(engineStandData)));
}

std::vector<const SceneObject*> ExhibitionRoom::solidObjects() const
{
    std::vector<const SceneObject*> objects{&stage_, &engineStand_};
    for (const SceneObject& partsStand : partsStands_) {
        objects.push_back(&partsStand);
    }
    return objects;
}

float ExhibitionRoom::partsStandTopMeters() const
{
    return topMeters(partsStands_.front());
}

float ExhibitionRoom::ceilingMeters() const
{
    return topMeters(stage_);
}

Lighting ExhibitionRoom::lighting() const
{
    Lighting lighting;
    lighting.directional.intensity = kIndoorDirectionalIntensity;
    lighting.ambientSkyColor = kIndoorAmbientSkyColor;
    lighting.ambientGroundColor = kIndoorAmbientGroundColor;

    const float lightHeight = ceilingMeters() - kLightBelowStageTopMeters;
    std::vector<LocalLight>& lights = lighting.localLights;

    for (std::size_t i = 0; i < kPartsStandCount; ++i) {
        const glm::vec2 standXZ = partsStandPositionXZ(i);
        const glm::vec3 target(standXZ.x, partsStandTopMeters() + kPartsSpotAimAboveStandMeters, standXZ.y);
        lights.push_back(aimedSpotLight(glm::vec3(standXZ.x, lightHeight, standXZ.y), target, kSpotBrightness,
                                        kPartsSpotRadiusMeters));
    }
    lights.push_back(
        aimedSpotLight(glm::vec3(0.0f, lightHeight, 0.0f),
                       glm::vec3(0.0f, topMeters(engineStand_) + kEngineSpotAimAboveStandMeters, 0.0f),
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

void ExhibitionRoom::draw(Renderer& renderer) const
{
    drawObject(renderer, stage_);
    drawObject(renderer, engineStand_);
    for (const SceneObject& partsStand : partsStands_) {
        drawObject(renderer, partsStand);
    }
}
