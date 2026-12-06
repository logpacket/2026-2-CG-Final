// 전시할 부품 목록과, 목록을 읽어 그릴 수 있는 상태로 만드는 함수.
#pragma once

#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/scene/SceneObject.h"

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

// 불러온 부품들. 모양(Mesh)은 meshes 가 갖고, objects[i] 가 meshes[i] 를 빌려 쓴다 (SceneObject.h).
// 주의: objects 가 meshes 의 원소를 가리키므로 meshes 에 원소를 더 넣거나 빼지 않는다 (재할당되면 포인터가 깨진다).
//       Exhibits 를 통째로 옮기는 것은 괜찮다. vector 를 옮겨도 원소의 주소는 그대로다.
struct Exhibits {
    std::vector<Mesh> meshes;
    std::vector<SceneObject> objects;
};

// 전시할 부품 목록. 부품마다 부품 받침대 하나에 올라가도록 위치와 회전이 정해져 있다.
std::vector<ExhibitSpec> exhibitSpecs();

// 부품의 가장 낮은 점이 높이 floorHeightMeters 에 오도록 놓는다 (부품 받침대 위라면 받침대 윗면 높이).
Exhibits loadExhibits(const std::vector<ExhibitSpec>& specs, float floorHeightMeters);

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;
};

// 광선에 맞은 부품 중 가장 가까운 것. 전시관·받침대는 넘기지 않아 클릭·드래그 대상에서 빠진다.
std::optional<ExhibitHit> pickExhibit(const std::vector<SceneObject>& exhibits, const Ray& ray);
