// 전시할 부품 목록과, 목록을 읽어 그릴 수 있는 상태로 만드는 함수.
#pragma once

#include "core/math/Aabb.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/Assembly.h"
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
    PartId id;
};

struct Exhibit {
    Mesh mesh;
    Aabb localBounds;
    Material material;
    Transform transform;
    PartId id;
};

std::vector<ExhibitSpec> exhibitSpecs();

std::vector<Exhibit> loadExhibits(const std::vector<ExhibitSpec>& specs);

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;
};

std::optional<ExhibitHit> pickExhibit(const std::vector<Exhibit>& exhibits, const Ray& ray);