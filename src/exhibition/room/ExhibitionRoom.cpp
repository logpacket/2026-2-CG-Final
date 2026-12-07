#include "exhibition/room/ExhibitionRoom.h"

#include "core/AssetPath.h"
#include "core/geometry/MeshData.h"
#include "core/geometry/MeshFallback.h"
#include "core/geometry/ObjLoader.h"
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
    return loadOrFallbackBox("ExhibitionRoom", [&] { return loadObj(assetPath(objPath)); });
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

std::vector<const SceneObject*> ExhibitionRoom::objects() const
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

float ExhibitionRoom::engineStandTopMeters() const
{
    return topMeters(engineStand_);
}

float ExhibitionRoom::highestStandTopMeters() const
{
    return glm::max(engineStandTopMeters(), partsStandTopMeters());
}

Aabb ExhibitionRoom::engineStandBounds() const
{
    return worldBounds(engineStand_);
}

float ExhibitionRoom::ceilingMeters() const
{
    return topMeters(stage_);
}
