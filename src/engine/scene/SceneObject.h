// 장면에 놓인 물체 하나: 어떤 모양(Mesh)을 어떤 재질로 어디에(Transform) 그리는지.
#pragma once

#include "core/geometry/Bvh.h"
#include "core/math/Aabb.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/scene/Transform.h"

// 주의: mesh 는 빌려 쓰는 포인터다. 같은 모델을 여러 곳에 놓을 때 Mesh 하나를 같이 쓰기 위해서다
//       (예: 부품 받침대 11개). Mesh 를 가진 쪽이 이 물체보다 오래 살아 있어야 하고, Mesh 를 담은 곳이
//       옮겨지면(vector 재할당, 이동) 포인터가 깨진다. bvh 도 같다. bvh 가 없으면 충돌하지 않는 물체다.
//       모델의 원점 보정(바닥에 세우기·가운데 맞추기)은 정점이 아니라 transform 에 넣는다. 정점 좌표를 옮기면
//       물체 공간에서 투영하는 텍스처(트라이플래너)가 밀린다.
struct SceneObject {
    const Mesh* mesh = nullptr;
    const Bvh* bvh = nullptr;
    Aabb localBounds;  // 모델 공간의 경계 상자. 바닥에 세우기·높이 계산에 쓴다
    Material material;
    Transform transform;
};

Aabb worldBounds(const SceneObject& object);

bool overlaps(const SceneObject& first, const SceneObject& second);
