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
    float farMeters = 100.0f;

    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;
    // projection(aspect) * view(). 월드 좌표를 클립 좌표로 옮긴다.
    glm::mat4 viewProjection(float aspect) const;
};

// 프레임버퍼의 폭 / 높이. 최소화해서 높이가 0 이면 1 을 돌려준다.
float aspectRatio(const glm::ivec2& framebufferSize);
