// 전시할 부품 목록과, 목록을 읽어 그릴 수 있는 상태로 만드는 함수.
#pragma once

#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/scene/Transform.h"

#include <glm/vec2.hpp>

#include <string>
#include <vector>

struct ExhibitSpec {
    std::string objPath;
    Material material;
    glm::vec2 floorPositionXZ{0.0f};
    float yawRadians = 0.0f;
};

struct Exhibit {
    Mesh mesh;
    Material material;
    Transform transform;
};

std::vector<ExhibitSpec> exhibitSpecs();

std::vector<Exhibit> loadExhibits(const std::vector<ExhibitSpec>& specs);
