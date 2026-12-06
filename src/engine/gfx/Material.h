// 재질: 겉모습(PBR 의 metallic-roughness 방식)과 질량을 정하는 밀도.
#pragma once

#include <glm/vec3.hpp>

class Texture;

// 주의: 색은 화면에 보이는 색(sRGB)으로 적는다. 렌더러가 선형으로 바꿔 셰이더에 넘긴다.
//       metallic 은 현실 재질이면 0(비금속) 아니면 1(금속)이다. 녹·페인트·세라믹은 비금속이다.
struct Material {
    // 비금속: 표면에서 퍼지는 색(albedo). 금속: 정면에서 본 반사색(F0)
    glm::vec3 baseColor{0.8f};
    float metallic = 0.0f;   // 0 ~ 1
    float roughness = 0.5f;  // 0 ~ 1. 0 = 거울처럼 매끈, 1 = 하이라이트가 넓게 퍼짐

    // 색 텍스처. 없으면 nullptr 이고 baseColor 만 쓴다. 가리키는 Texture 는 이 재질로 그리는 동안 살아 있어야 한다.
    // 텍스처는 물체 공간에서 x·y·z 세 방향으로 투영해 입힌다(트라이플래너). 모델의 UV 는 쓰지 않는다.
    const Texture* baseColorMap = nullptr;
    float baseColorMapStrength = 1.0f;  // 0 = baseColor 만, 1 = 텍스처 색만. 그 사이는 둘을 섞는다
    float baseColorMapMeters = 4.0f;    // 텍스처 한 장이 물체 위에서 덮는 길이(m). 작을수록 무늬가 촘촘하다

    float densityKgPerCubicMeter = 1000.0f;
};
