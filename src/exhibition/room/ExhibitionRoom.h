// 전시 공간: 원형 전시관(exhibitionStage), 한가운데의 엔진 받침대(engineStand),
// 그 둘레를 원형으로 두른 부품 받침대(partsStand) 11개.
#pragma once

#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/render/Renderer.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <string>

constexpr std::size_t kPartsStandCount = 11;
// 부품 받침대들이 놓이는 원의 반지름. 가운데 엔진 받침대(반지름 약 6 m)와 받침대 위 부품(길이 최대 약 6 m)이
// 서로 겹치지 않을 만큼 띄운다. 이웃한 받침대 중심 사이는 약 25 m 다.
constexpr float kPartsStandRingRadiusMeters = 45.0f;
// 드래그로 부품을 옮길 수 있는 바닥 범위(원의 반지름). 전시관 안쪽 벽(반지름 약 67 m)에서 조금 떨어뜨린다.
constexpr float kRoomFloorRadiusMeters = 64.0f;

// index 번째 부품 받침대가 놓이는 바닥 위치 (x, z). 0 번은 +Z 쪽(처음 카메라가 있는 쪽)이고,
// 위에서 내려다볼 때 반시계 방향으로 같은 간격으로 돈다. index < kPartsStandCount 여야 한다.
glm::vec2 partsStandPositionXZ(std::size_t index);

// index 번째 부품 받침대 위치의 y축 회전각. 받침대 위 부품이 모두 같은 방향으로 가운데를 보게 할 때 쓴다.
float partsStandYawRadians(std::size_t index);

// 바닥 위 위치를 전시관 바닥(반지름 kRoomFloorRadiusMeters 인 원) 안으로 끌어온다. y 는 그대로 둔다.
glm::vec3 clampToRoomFloor(const glm::vec3& position);

// 주의: 세 모델은 모두 가장 낮은 점이 바닥(y = 0)에 오도록 올려서 그린다.
//       exhibitionStage.obj 는 면이 안쪽을 향하게 만들어져 있어서, 전시관 안에서 보이는 바닥이 모델의 맨 아래 면이다.
//       그래서 맨 아래 면을 y = 0 에 맞추면 부품 배치 기준인 바닥 높이 0 과 일치한다.
class ExhibitionRoom {
public:
    ExhibitionRoom();

    void draw(Renderer& renderer) const;

    // 부품 받침대 윗면의 높이(바닥 기준). 부품은 이 높이 위에 놓는다.
    float partsStandTopMeters() const { return partsStand_.heightMeters; }

private:
    // 모델 하나와, 그 모델을 바닥 위 (x, z) 에 세우기 위한 값
    struct Piece {
        Mesh mesh;
        glm::vec3 originOffset{0.0f};  // 모델의 바닥 중앙을 원점으로 옮기는 이동량
        float heightMeters = 0.0f;
    };

    static Piece loadPiece(const std::string& objPath);
    static void drawPiece(Renderer& renderer, const Piece& piece, const Material& material,
                          const glm::vec2& floorPositionXZ, float yawRadians);

    Piece stage_;
    Piece engineStand_;
    Piece partsStand_;
};
