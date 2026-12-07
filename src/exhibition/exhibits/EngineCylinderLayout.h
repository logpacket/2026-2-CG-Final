// 직렬 4기통 엔진의 부품 배치: 실린더 · 밸브 · 캠샤프트 · 점화 플러그의 위치와 위상. 기준은 OBJ 에 있는 부품 한 개의 자리다.
#pragma once

#include <glm/vec3.hpp>

#include <array>
#include <cstddef>

namespace engine_layout {

constexpr float kPi = 3.14159265358979323846f;

constexpr std::size_t kCylinderCount = 4;
constexpr std::size_t kValveCount = 16;
constexpr std::size_t kCamshaftCount = 2;

struct CylinderPlacement {
    float zOffset;
    float crankPhase;
    float firingPhase;
};

// 피스톤 및 커넥팅 로드 배치와 크랭크축 위상
inline constexpr std::array<CylinderPlacement, kCylinderCount> kCylinders{{
    {0.0f, 0.0f, 0.0f},
    {1.222806f, kPi, 3.0f * kPi},
    {2.444158f, kPi, kPi},
    {3.680972f, 0.0f, 2.0f * kPi},
}};

// 점화 플러그 배치
inline constexpr std::array<glm::vec3, kCylinderCount> kSparkPlugOffsets{{
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.240974f},
    {0.0f, 0.0f, 2.467033f},
    {0.0f, 0.0f, 3.659490f},
}};

// 캠샤프트 배치
inline constexpr std::array<glm::vec3, kCamshaftCount> kCamshaftOffsets{{
    {0.0f, 0.0f, 0.0f},
    {0.761681f, 0.0f, 0.0f},
}};

struct ValvePlacement {
    glm::vec3 offset;
    std::size_t cylinder;
    bool secondBank;
};

// 실린더마다 밸브 및 스프링 4세트를 배치한다.
inline constexpr std::array<ValvePlacement, kValveCount> kValves{{
    // Cylinder 1
    {{0.0f, 0.008285f, -4.039646f}, 0, false},
    {{0.0f, 0.008285f, -3.664988f}, 0, false},
    {{0.726203f, 0.004809f, -4.036100f}, 0, true},
    {{0.726203f, 0.004809f, -3.661443f}, 0, true},

    // Cylinder 2
    {{0.0f, 0.008285f, -2.829230f}, 1, false},
    {{0.0f, 0.008285f, -2.454572f}, 1, false},
    {{0.726203f, 0.004809f, -2.808778f}, 1, true},
    {{0.726203f, 0.004809f, -2.434120f}, 1, true},

    // Cylinder 3
    {{0.0f, 0.008285f, -1.555552f}, 2, false},
    {{0.0f, 0.008285f, -1.180893f}, 2, false},
    {{0.726203f, 0.004809f, -1.552722f}, 2, true},
    {{0.726203f, 0.004809f, -1.178065f}, 2, true},

    // Cylinder 4
    {{0.0f, 0.008285f, -0.374657f}, 3, false},
    {{0.0f, 0.0f, 0.0f}, 3, false},
    {{0.726203f, 0.004809f, -0.374657f}, 3, true},
    {{0.726203f, 0.004809f, 0.0f}, 3, true},
}};

}  // namespace engine_layout
