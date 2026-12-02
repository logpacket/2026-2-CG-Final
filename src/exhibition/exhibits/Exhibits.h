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
    Aabb localBounds;  // 모델 좌표계의 경계 상자
    Material material;
    Transform transform;
};

std::vector<ExhibitSpec> exhibitSpecs();

std::vector<Exhibit> loadExhibits(const std::vector<ExhibitSpec>& specs);

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;  // 광선 시작점에서 맞은 곳까지의 t
};

// 광선에 가장 먼저 맞는 부품. 지금은 부품의 월드 AABB 로 검사한다.
std::optional<ExhibitHit> pickExhibit(const std::vector<Exhibit>& exhibits, const Ray& ray);
