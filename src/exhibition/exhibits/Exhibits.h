// 전시할 부품 목록: 어떤 OBJ 를 어떤 재질로 어느 받침대에 놓을지. 불러와서 움직이는 일은 ExhibitSet 이 한다.
#pragma once

#include "engine/gfx/Material.h"

#include <glm/vec2.hpp>

#include <string>
#include <vector>

// 주의: 모델은 실제 엔진의 약 12 배 크기다. 부피로 질량을 구할 때 실제 크기로 되돌려 잰다.
inline constexpr float kRealMetersPerModelMeter = 1.0f / 12.0f;

struct ExhibitSpec {
    std::string objPath;
    Material material;
    // 주의: 0 이면 재질 밀도 × 실제 크기의 부피로 구한다. 모델이 속 빈 껍데기면 실제보다 훨씬 가벼워지므로 아는 무게를 적는다.
    float massKg = 0.0f;
    glm::vec2 floorPositionXZ{0.0f};
    float yawRadians = 0.0f;
};

// 전시할 부품 목록. 부품마다 부품 받침대 하나에 올라가도록 위치와 회전이 정해져 있다.
std::vector<ExhibitSpec> exhibitSpecs();
