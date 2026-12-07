// 전시할 부품 목록: 어떤 OBJ 를 어떤 재질로 어느 받침대에 놓을지. 불러와서 움직이는 일은 ExhibitSet 이 한다.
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
    std::string id;
    std::string displayName;  // UI 에 보이는 이름 (영어)
};

// 전시할 부품 목록. 부품마다 부품 받침대 하나에 올라가도록 위치와 회전이 정해져 있다.
std::vector<ExhibitSpec> exhibitSpecs();

// 목록에 없는 ID 면 ID 를 그대로 돌려준다.
std::string exhibitDisplayName(const std::string& partId);