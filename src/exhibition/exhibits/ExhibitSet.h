// 불러온 전시 부품 전체. 부품을 바닥에 놓고, 광선으로 고르고, 서로 겹치지 않게 옮긴다.
#pragma once

#include "core/geometry/Bvh.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/MoveResolver.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/Exhibits.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>
#include <vector>

// 불러와서 GPU 에 올린 부품 하나. mesh 와 bvh 는 같은 MeshData 에서 만든다.
struct Exhibit {
    Mesh mesh;
    Bvh bvh;  // 피킹과 충돌 검사에 쓰는 모델 좌표계의 BVH. 모델 좌표계의 경계 상자도 여기서 얻는다
    Material material;
    Transform transform;
};

struct ExhibitHit {
    std::size_t index = 0;
    float distance = 0.0f;  // 광선 시작점에서 맞은 곳까지의 t
};

// 확장: 부품을 회전하거나 조립하는 기능도 moveTo 처럼 이 클래스의 메서드로 더한다.
// 주의: Mesh 를 만들므로 GL 컨텍스트가 있어야 한다.
//       부품은 읽기 전용으로만 내보내고 이 클래스의 메서드로만 움직인다. 그래야 겹침 검사를 건너뛰는 이동이 없다.
class ExhibitSet {
public:
    // 목록의 OBJ 를 읽어 GPU 에 올리고 바닥에 놓는다. 읽지 못한 부품은 로그를 남기고 1 m 상자로 대신한다.
    explicit ExhibitSet(const std::vector<ExhibitSpec>& specs);

    std::size_t size() const { return exhibits_.size(); }
    const Exhibit& operator[](std::size_t index) const { return exhibits_[index]; }

    // 월드 광선에 가장 먼저 맞는 부품. 부품의 표면(삼각형)에 맞아야 한다.
    std::optional<ExhibitHit> pick(const Ray& rayWorld) const;

    // index 번 부품을 target 위치로 옮긴다. avoidOverlap 이면 다른 부품과 겹치지 않게 한다 (resolveMove 참고).
    MoveOutcome moveTo(std::size_t index, const glm::vec3& target, bool avoidOverlap);

private:
    // index 번 부품을 candidate 위치·회전·크기로 놓았을 때 다른 부품과 겹치는지
    bool collidesWithOthers(std::size_t index, const Transform& candidate) const;

    std::vector<Exhibit> exhibits_;
};
