// 전시 공간: 원형 전시관(exhibitionStage), 한가운데의 엔진 받침대(engineStand),
// 그 둘레를 원형으로 두른 부품 받침대(partsStand) 11개.
#pragma once

#include "core/geometry/Bvh.h"
#include "core/geometry/MeshData.h"
#include "core/math/CircleCollision.h"
#include "engine/gfx/Mesh.h"
#include "engine/gfx/Texture.h"
#include "engine/render/Lighting.h"
#include "engine/render/Renderer.h"
#include "engine/scene/SceneObject.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>
#include <vector>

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

// 주의: 받침대 두 모델은 가장 낮은 점이 바닥(y = 0)에 오도록 놓는다.
//       전시관(exhibitionStage) 은 바닥판에 두께가 있으므로, 맨 아래 점이 아니라 바닥판 윗면을 y = 0 에 맞춘다.
//       바닥판 윗면은 모델에서 찾는다 (아래쪽 절반에서 위를 향한 면 중 가장 높은 면). 모델을 다시 내보내도 따라간다.
class ExhibitionRoom {
public:
    ExhibitionRoom();

    // 물체들이 자기 멤버(Mesh, 나무 텍스처)를 포인터로 가리키므로 복사·이동하지 않는다.
    ExhibitionRoom(const ExhibitionRoom&) = delete;
    ExhibitionRoom& operator=(const ExhibitionRoom&) = delete;
    ExhibitionRoom(ExhibitionRoom&&) = delete;
    ExhibitionRoom& operator=(ExhibitionRoom&&) = delete;
    ~ExhibitionRoom() = default;

    void draw(Renderer& renderer) const;

    // 부품 받침대 윗면의 높이(바닥 기준). 부품은 이 높이 위에 놓는다.
    float partsStandTopMeters() const;
    float ceilingMeters() const;

    // 부품이 부딪히는 물체: 전시관(바닥·벽), 엔진 받침대, 부품 받침대
    std::vector<const SceneObject*> solidObjects() const;

    // 1인칭 카메라가 부딪히는 것 (위에서 본 바닥 평면): 전시관 벽 안쪽 원과, 받침대 원 12개(부품 11 + 엔진 1).
    CircleColliders cameraColliders() const { return cameraColliders_; }

    // 실내 전시관 조명. 받침대마다 위에서 비추는 스포트라이트, 천장 조명(아래로 넓게 퍼지는 스포트라이트),
    // 약하게 줄인 방향광·앰비언트로 이루어진다. 광원 높이는 전시관 모델 높이에서 정하므로 모델이 바뀌어도 따라간다.
    Lighting lighting() const;

private:
    // 모델 데이터는 바닥판 높이를 찾는 데도 쓰므로 한 번만 읽어 넘긴다.
    ExhibitionRoom(const MeshData& stageData, const MeshData& engineStandData,
                   const MeshData& partsStandData);

    // 모양(Mesh)은 여기서 갖고, 아래 물체들은 빌려 쓴다. 부품 받침대 11개는 partsStandMesh_ 하나를 같이 쓴다.
    // 주의: 멤버는 선언 순서대로 만들어지므로 Mesh·텍스처를 물체보다 위에 둔다.
    Mesh stageMesh_;
    Mesh engineStandMesh_;
    Mesh partsStandMesh_;
    Bvh stageBvh_;
    Bvh engineStandBvh_;
    Bvh partsStandBvh_;
    std::optional<Texture> woodTexture_;  // 받침대 나뭇결. 파일을 못 읽으면 비어 있고 색만으로 그린다

    SceneObject stage_;
    SceneObject engineStand_;
    std::vector<SceneObject> partsStands_;  // kPartsStandCount 개, partsStandPositionXZ(i) 순서
    CircleColliders cameraColliders_;
};
