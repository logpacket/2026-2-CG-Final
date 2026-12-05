// 엔진 부품에 쓰는 PBR 재질. 모든 부품은 금속(metallic = 1)이고 색과 거칠기만 다르다.
#pragma once

#include "engine/gfx/Material.h"

// 확장: 새 재질은 같은 형식의 함수를 추가하고 Exhibits.cpp 의 exhibitSpecs() 에서 고른다.
// 주의: 금속의 baseColor 는 정면에서 본 반사색이다. 금속은 퍼지는 빛이 없어서 이 색이 하이라이트와 반사에 입혀진다.

Material darkGrayMetalMaterial();  // 어두운 회색 금속: 따로 정하지 않은 부품 (기본)
Material darkCeramicMetalMaterial();  // 약간 어두운 세라믹 색 금속: 실린더 블록, 실린더 헤드, 헤드 커버
Material grayMetalMaterial();      // 회색 금속: 피스톤, 커넥팅 로드
Material blackMetalMaterial();     // 검은 금속: 오일 팬
Material polishedSteelMaterial();  // 빛이 쨍하게 반사되는 스틸: 흡기·배기 매니폴드
