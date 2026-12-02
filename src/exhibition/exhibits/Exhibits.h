// 전시할 부품 목록: 어떤 OBJ 를 어떤 재질로 바닥 어디에 놓을지. 불러와서 움직이는 일은 ExhibitSet 이 한다.
#pragma once

#include "engine/gfx/Material.h"

#include <glm/vec2.hpp>

#include <string>
#include <vector>

// 부품 하나를 어디에 어떻게 놓을지 적은 데이터
struct ExhibitSpec {
    std::string objPath;  // assets/ 기준 경로. 예) "models/gear.obj"
    Material material;
    glm::vec2 floorPositionXZ{0.0f};  // 바닥 위에 놓을 자리 (x, z), m. 부품의 가로 중심이 여기에 온다
    float yawRadians = 0.0f;          // y축 회전
};

// 확장: 부품을 더하려면 Exhibits.cpp 의 목록에 한 줄을 추가한다.
std::vector<ExhibitSpec> exhibitSpecs();
