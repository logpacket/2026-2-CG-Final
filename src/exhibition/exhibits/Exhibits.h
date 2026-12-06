// 전시할 부품 목록과, 목록을 읽어 그릴 수 있는 상태로 만드는 함수.
#pragma once

#include "core/math/Aabb.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/scene/Transform.h"

#include <glm/vec2.hpp>

#include <cstddef>
#include <optional>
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
    Aabb localBounds;
    Material material;
    Transform transform;
};

// 전시할 부품 목록. 부품마다 부품 받침대 하나에 올라가도록 위치와 회전이 정해져 있다.
std::vector<ExhibitSpec> exhibitSpecs();

// 부품의 가장 낮은 점이 높이 floorHeightMeters 에 오도록 놓는다 (부품 받침대 위라면 받침대 윗면 높이).
std::vector<Exhibit> loadExhibits(const std::vector<ExhibitSpec>& specs, float floorHeightMeters);

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;
};

std::optional<ExhibitHit> pickExhibit(const std::vector<Exhibit>& exhibits, const Ray& ray);
