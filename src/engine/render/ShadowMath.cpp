#include "engine/render/ShadowMath.h"

#include <glm/common.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/geometric.hpp>

#include <cmath>

namespace {

constexpr float kShadowNearPerRange = 0.25f;  // near = 영향 거리 × 이 값
constexpr float kConeMargin = 1.1f;           // 그림자 맵이 바깥쪽 원뿔보다 이만큼 넓게 덮는다
constexpr float kMaxHalfFovRadians = 1.4f;    // 약 80°. 이보다 넓으면 원근 투영이 심하게 늘어진다
constexpr float kStraightUpOrDown = 0.99f;    // 방향의 |y| 가 이보다 크면 위쪽 기준 벡터를 +Z 로 바꾼다

float halfFov(const LocalLight& light)
{
    return glm::min(light.outerConeRadians * kConeMargin, kMaxHalfFovRadians);
}

}  // namespace

glm::mat4 spotShadowViewProjection(const LocalLight& light)
{
    const glm::vec3 direction = glm::normalize(light.direction);
    // lookAt 은 바라보는 방향과 위쪽 기준이 나란하면 깨지므로, 거의 수직이면 +Z 를 위쪽으로 쓴다
    const glm::vec3 up =
        std::abs(direction.y) > kStraightUpOrDown ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    const glm::mat4 view = glm::lookAt(light.position, light.position + direction, up);
    const glm::mat4 projection = glm::perspective(2.0f * halfFov(light), 1.0f,
                                                  light.rangeMeters * kShadowNearPerRange, light.rangeMeters);
    return projection * view;
}

float spotShadowTexelAngle(const LocalLight& light, int shadowMapSize)
{
    return 2.0f * std::tan(halfFov(light)) / static_cast<float>(shadowMapSize);
}

bool sphereTouchesSpotCone(const glm::vec3& center, float radius, const LocalLight& light)
{
    const glm::vec3 direction = glm::normalize(light.direction);
    const glm::vec3 toCenter = center - light.position;
    const float along = glm::dot(toCenter, direction);  // 원뿔 축을 따라 잰 거리
    if (along < -radius || along - radius > light.rangeMeters) {
        return false;
    }
    // 원뿔 옆면까지의 (부호 있는) 거리가 반지름보다 작으면 걸친다
    const float across = glm::length(toCenter - direction * along);
    const float angle = halfFov(light);
    return across * std::cos(angle) - along * std::sin(angle) <= radius;
}
