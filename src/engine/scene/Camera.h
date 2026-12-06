// 카메라: 어디서 어디를 보는지와 원근 투영.
#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

struct Camera {
    glm::vec3 position{0.0f, 7.0f, 15.0f};
    glm::vec3 target{0.0f, 1.0f, 0.0f};
    float fovYRadians = 0.785398f;
    float nearMeters = 0.1f;
    float farMeters = 300.0f;  // 전시관(지름 140 m)의 먼 쪽 벽까지 보이도록

    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;
    glm::mat4 viewProjection(float aspect) const;
};

float aspectRatio(const glm::ivec2& framebufferSize);
