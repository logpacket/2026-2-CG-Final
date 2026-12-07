#include "engine/render/ShadowMath.h"

#include "TestFramework.h"

#include <glm/vec4.hpp>

#include <cmath>

namespace {

constexpr double kEpsilon = 1e-3;

// 천장(64 m)에서 받침대 위(7 m)를 수직으로 비추는 전시관 스포트라이트와 같은 모양
LocalLight ceilingSpot()
{
    LocalLight light;
    light.position = glm::vec3(0.0f, 64.0f, 45.0f);
    light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    light.rangeMeters = 114.0f;
    light.outerConeRadians = 0.105f;
    light.innerConeRadians = 0.074f;
    return light;
}

glm::vec3 toNdc(const glm::mat4& matrix, const glm::vec3& point)
{
    const glm::vec4 clip = matrix * glm::vec4(point, 1.0f);
    return glm::vec3(clip) / clip.w;
}

}  // namespace

TEST_CASE(spotShadowMatrixPutsAimedPointAtMapCenter)
{
    const glm::vec3 ndc = toNdc(spotShadowViewProjection(ceilingSpot()), glm::vec3(0.0f, 7.0f, 45.0f));
    CHECK_NEAR(ndc.x, 0.0, kEpsilon);
    CHECK_NEAR(ndc.y, 0.0, kEpsilon);
    CHECK(ndc.z > -1.0f && ndc.z < 1.0f);
    CHECK(!std::isnan(ndc.z));
}

TEST_CASE(spotShadowMatrixKeepsFartherPointsDeeper)
{
    const glm::mat4 matrix = spotShadowViewProjection(ceilingSpot());
    const float standTop = toNdc(matrix, glm::vec3(0.0f, 5.5f, 45.0f)).z;
    const float partTop = toNdc(matrix, glm::vec3(0.0f, 8.0f, 45.0f)).z;
    CHECK(partTop < standTop);
}

TEST_CASE(sphereTouchesSpotConeOnlyInsideConeAndRange)
{
    const LocalLight light = ceilingSpot();
    CHECK(sphereTouchesSpotCone(glm::vec3(0.0f, 7.0f, 45.0f), 3.0f, light));       // 비추는 받침대
    CHECK(!sphereTouchesSpotCone(glm::vec3(0.0f, 7.0f, 20.0f), 3.0f, light));      // 이웃 받침대 쪽 (옆으로 25 m)
    CHECK(!sphereTouchesSpotCone(glm::vec3(0.0f, 80.0f, 45.0f), 3.0f, light));     // 광원 뒤 (위)
    CHECK(!sphereTouchesSpotCone(glm::vec3(0.0f, -100.0f, 45.0f), 3.0f, light));   // 영향 거리 밖
    CHECK(sphereTouchesSpotCone(glm::vec3(0.0f, 0.0f, 0.0f), 80.0f, light));       // 전시관 전체를 감싸는 큰 구
}
