// 표면의 재질: PBR 의 metallic-roughness 방식.
#pragma once

#include <glm/vec3.hpp>

// 주의: 색은 화면에 보이는 색(sRGB)으로 적는다. 렌더러가 선형으로 바꿔 셰이더에 넘긴다.
//       metallic 은 현실 재질이면 0(비금속) 아니면 1(금속)이다. 녹·페인트·세라믹은 비금속이다.
struct Material {
    // 비금속: 표면에서 퍼지는 색(albedo). 금속: 정면에서 본 반사색(F0)
    glm::vec3 baseColor{0.8f};
    float metallic = 0.0f;   // 0 ~ 1
    float roughness = 0.5f;  // 0 ~ 1. 0 = 거울처럼 매끈, 1 = 하이라이트가 넓게 퍼짐
    // 절차적 3D 노이즈로 roughness 를 위치마다 ± 이만큼 흔든다 (0 ~ 0.5). 주물 표면의 얼룩을 흉내 낸다.
    float roughnessVariation = 0.0f;
};
