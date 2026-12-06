#include "exhibition/room/ExhibitionRoom.h"

#include "core/AssetPath.h"
#include "core/geometry/MeshData.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"
#include "core/math/Aabb.h"
#include "engine/gfx/Material.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <stdexcept>

namespace {

constexpr float kTwoPi = 6.28318530718f;
constexpr float kFallbackBoxMeters = 1.0f;
constexpr float kUpFacingMinNormalY = 0.99f;  // 이보다 노멀이 위를 향하면 수평으로 위를 향한 면으로 본다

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
    : stage_(loadPiece("models/exhibitionStage.obj", Base::FloorSurface)),
      engineStand_(loadPiece("models/engineStand.obj", Base::LowestPoint)),
      partsStand_(loadPiece("models/partsStand.obj", Base::LowestPoint)),
      woodTexture_(loadTextureOrNone(kWoodTexturePath))
{}

void ExhibitionRoom::draw(Renderer& renderer) const
{
    const Texture* wood = woodTexture_ ? &*woodTexture_ : nullptr;
    const Material engineStandMaterial{kWoodTint, 0.0f, kWoodRoughness, wood, kWoodTextureStrength,
                                       kEngineStandWoodMeters};
    const Material partsStandMaterial{kWoodTint, 0.0f, kWoodRoughness, wood, kWoodTextureStrength,
                                      kPartsStandWoodMeters};

    drawPiece(renderer, stage_, kStageMaterial, glm::vec2(0.0f), 0.0f);
    drawPiece(renderer, engineStand_, engineStandMaterial, glm::vec2(0.0f), 0.0f);
    for (std::size_t i = 0; i < kPartsStandCount; ++i) {
        drawPiece(renderer, partsStand_, partsStandMaterial, partsStandPositionXZ(i), partsStandYawRadians(i));
    }
}

ExhibitionRoom::Piece ExhibitionRoom::loadPiece(const std::string& objPath, Base base)
{
    const MeshData data = loadMeshOrBox(objPath);
    const Aabb bounds = computeBounds(data);
    const glm::vec3 center = bounds.center();
    const float baseY = base == Base::FloorSurface ? floorSurfaceHeight(data, bounds) : bounds.min.y;
    return {Mesh(data), glm::vec3(-center.x, -baseY, -center.z), bounds.max.y - baseY};
}

// 모델 행렬 = 바닥 위치로 이동 · y축 회전 · 모델의 바닥 중앙을 원점으로 옮기기 (오른쪽부터 적용)
void ExhibitionRoom::drawPiece(Renderer& renderer, const Piece& piece, const Material& material,
                               const glm::vec2& floorPositionXZ, float yawRadians)
{
    const glm::mat4 placed =
        glm::translate(glm::mat4(1.0f), glm::vec3(floorPositionXZ.x, 0.0f, floorPositionXZ.y));
    const glm::mat4 rotated = glm::rotate(placed, yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    renderer.draw(piece.mesh, material, glm::translate(rotated, piece.originOffset));
}
