#include "exhibition/room/ExhibitionRoom.h"

#include "core/AssetPath.h"
#include "core/geometry/MeshData.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"
#include "core/math/Aabb.h"
#include "engine/gfx/Material.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cassert>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace {

constexpr float kTwoPi = 6.28318530718f;
constexpr float kFallbackBoxMeters = 1.0f;

// 전시관과 받침대는 전시물이 아니므로 금속이 아닌 무광 재질로 둔다.
constexpr Material kStageMaterial{{0.30f, 0.30f, 0.32f}, 0.0f, 0.80f};
constexpr Material kStandMaterial{{0.82f, 0.82f, 0.80f}, 0.0f, 0.45f};

MeshData loadMeshOrBox(const std::string& objPath)
{
    try {
        return loadObj(assetPath(objPath));
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[ExhibitionRoom] %s (drawing a box instead)\n", error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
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
    : stage_(loadPiece("models/exhibitionStage.obj")), engineStand_(loadPiece("models/engineStand.obj")),
      partsStand_(loadPiece("models/partsStand.obj"))
{}

void ExhibitionRoom::draw(Renderer& renderer) const
{
    drawPiece(renderer, stage_, kStageMaterial, glm::vec2(0.0f), 0.0f);
    drawPiece(renderer, engineStand_, kStandMaterial, glm::vec2(0.0f), 0.0f);
    for (std::size_t i = 0; i < kPartsStandCount; ++i) {
        drawPiece(renderer, partsStand_, kStandMaterial, partsStandPositionXZ(i), partsStandYawRadians(i));
    }
}

ExhibitionRoom::Piece ExhibitionRoom::loadPiece(const std::string& objPath)
{
    const MeshData data = loadMeshOrBox(objPath);
    const Aabb bounds = computeBounds(data);
    const glm::vec3 center = bounds.center();
    return {Mesh(data), glm::vec3(-center.x, -bounds.min.y, -center.z), bounds.max.y - bounds.min.y};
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
