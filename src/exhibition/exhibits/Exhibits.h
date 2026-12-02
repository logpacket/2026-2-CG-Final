// 전시할 부품 목록: 어떤 OBJ 를 어떤 재질로 바닥 어디에 놓을지. 불러와서 움직이는 일은 ExhibitSet 이 한다.
#pragma once

#include "engine/gfx/Material.h"

#include <glm/vec2.hpp>

#include <string>
#include <vector>

struct ExhibitSpec {
    std::string objPath;
    Material material;
    glm::vec2 floorPositionXZ{0.0f};
    float yawRadians = 0.0f;
};

// 확장: 부품을 더하려면 Exhibits.cpp 의 목록에 한 줄을 추가한다.
std::vector<ExhibitSpec> exhibitSpecs();
