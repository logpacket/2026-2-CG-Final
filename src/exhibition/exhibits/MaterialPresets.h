// 엔진 부품에 쓰는 PBR 재질 상수. 모든 부품은 금속(metallic = 1)이고 색과 거칠기만 다르다.
#pragma once

#include "engine/gfx/Material.h"

#include <glm/vec3.hpp>

// 확장: 새 재질은 makeMetal() 로 상수를 하나 추가하고 Exhibits.cpp 의 exhibitSpecs() 에서 고른다.
// 주의: 금속의 baseColor 는 정면에서 본 반사색이다. 금속은 퍼지는 빛이 없어서 이 색이 하이라이트와 반사에 입혀진다.
//       가공된 강철은 꽤 매끈하므로 roughness 는 0.1 ~ 0.3 으로 둔다 (0 이면 비현실적인 거울이 된다).

inline constexpr float kSteelKgPerCubicMeter = 7850.0f;
inline constexpr float kAluminumKgPerCubicMeter = 2700.0f;

// 금속 재질을 만든다. metallic 을 1 로 고정해, 부품 재질이 모두 금속이라는 규칙을 이 함수 한 곳에서 지킨다.
// constexpr 이라 아래 상수들은 컴파일할 때 값이 정해진다.
constexpr Material makeMetal(const glm::vec3& baseColor, float roughness, float densityKgPerCubicMeter)
{
    Material material{baseColor, 1.0f, roughness};
    material.densityKgPerCubicMeter = densityKgPerCubicMeter;
    return material;
}

// 어두운 회색 금속: 따로 정하지 않은 부품 (기본)
inline constexpr Material kDarkGrayMetal = makeMetal({0.32f, 0.32f, 0.34f}, 0.25f, kSteelKgPerCubicMeter);

// 약간 어두운 세라믹 색 금속: 실린더 블록, 실린더 헤드, 헤드 커버. 세라믹의 상아색에 회색을 섞었다.
inline constexpr Material kDarkCeramicMetal =
    makeMetal({0.60f, 0.58f, 0.54f}, 0.30f, kAluminumKgPerCubicMeter);

// 회색 금속: 피스톤, 커넥팅 로드
inline constexpr Material kGrayMetal = makeMetal({0.52f, 0.53f, 0.55f}, 0.22f, kAluminumKgPerCubicMeter);

// 검은 금속: 오일 팬. 금속은 반사율이 0 에 가까울 수 없지만, 전시용으로 거의 검게 보이도록 아주 낮게 둔다.
inline constexpr Material kBlackMetal = makeMetal({0.08f, 0.08f, 0.09f}, 0.30f, kSteelKgPerCubicMeter);

// 빛이 쨍하게 반사되는 스틸: 흡기·배기 매니폴드. 거칠기를 낮춰 하이라이트가 작고 강하게 맺힌다.
inline constexpr Material kPolishedSteel = makeMetal({0.66f, 0.67f, 0.68f}, 0.10f, kSteelKgPerCubicMeter);
