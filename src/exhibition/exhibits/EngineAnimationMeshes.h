// 직렬 4기통 엔진의 메시: 전시용으로 같은 부품을 실린더 수만큼 복제해 합친 메시와, 구동 중에 하나씩 따로 그리는 메시.
#pragma once

#include "core/geometry/MeshData.h"
#include "engine/gfx/Mesh.h"
#include "exhibition/exhibits/EngineAnimation.h"

#include <glm/mat4x4.hpp>

#include <string>
#include <vector>

// 전시물 하나의 메시. 피스톤 · 밸브 · 캠샤프트 · 점화 플러그는 실린더 배치대로 복제해 합치고, 나머지는 OBJ 그대로다.
MeshData loadEngineExhibitMesh(const std::string& partId, const std::string& objPath);

// 그릴 메시 하나와, 부품의 모델 행렬 오른쪽에 곱할 행렬.
struct MeshPiece {
    const Mesh* mesh = nullptr;
    glm::mat4 local{1.0f};
};

// 구동 중에 따로 움직이는 부품 한 개씩의 메시. OBJ 경로는 exhibitSpecs() 에서 찾는다.
struct EngineAnimationMeshes {
    EngineAnimationMeshes();

    // 구동 중인 부품을 그릴 조각들. 따로 움직이지 않는 부품은 exhibitMesh 한 조각 그대로다.
    // 주의: 조각은 이 객체와 exhibitMesh 의 Mesh 를 가리키므로 둘보다 오래 들고 있지 않는다.
    std::vector<MeshPiece> piecesOf(const std::string& partId, const Mesh& exhibitMesh,
                                    const InlineFourEngineMotion& motion) const;

    Mesh piston;
    Mesh connectingRod;
    Mesh valve;
    Mesh valveSpring;
    Mesh camshaft;
};
