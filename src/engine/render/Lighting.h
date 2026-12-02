// 장면 조명: 방향광 하나와 앰비언트. 값만 담은 구조체라 ImGui 패널에 바로 연결할 수 있다.
#pragma once

#include <glm/vec3.hpp>

struct DirectionalLight {
    glm::vec3 direction{-0.5f, -1.0f, -0.35f};
    glm::vec3 color{1.0f, 0.97f, 0.92f};
    float intensity = 1.0f;
};

struct Lighting {
    DirectionalLight directional;
    glm::vec3 ambientColor{0.35f, 0.37f, 0.42f};
};
