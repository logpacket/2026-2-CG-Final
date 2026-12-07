// 직렬 4기통 엔진의 메시: 전시용으로 같은 부품을 실린더 수만큼 복제해 합친 메시와, 구동 중에 하나씩 따로 그리는 메시.
#pragma once

#include "core/geometry/MeshData.h"
#include "engine/gfx/Mesh.h"

#include <string>

// 전시물 하나의 메시. 피스톤 · 밸브 · 캠샤프트 · 점화 플러그는 실린더 배치대로 복제해 합치고, 나머지는 OBJ 그대로다.
MeshData loadEngineExhibitMesh(const std::string& partId, const std::string& objPath);

// 구동 중에 따로 움직이는 부품 한 개씩의 메시. OBJ 경로는 exhibitSpecs() 에서 찾는다.
struct EngineAnimationMeshes {
    EngineAnimationMeshes();

    Mesh piston;
    Mesh connectingRod;
    Mesh valve;
    Mesh valveSpring;
    Mesh camshaft;
};
