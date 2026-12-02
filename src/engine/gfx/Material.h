// 표면의 색과 질감. 지금은 Blinn-Phong 이 쓰고, PBR 로 바꿔도 같은 값을 쓴다.
#pragma once

#include <glm/vec3.hpp>

struct Material {
    glm::vec3 baseColor{0.8f};
    float metallic = 0.0f;
    float roughness = 0.5f;
};
