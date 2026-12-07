// 엔진 구동 중에 따로 움직이는 부품(피스톤, 커넥팅 로드, 밸브, 밸브 스프링)의 메시. 부품 OBJ 에서 오브젝트별로 떼어 읽는다.
#pragma once

#include "engine/gfx/Mesh.h"

struct EngineAnimationMeshes {
    EngineAnimationMeshes();

    Mesh piston;
    Mesh connectingRod;
    Mesh valve;
    Mesh valveSpring;
};
