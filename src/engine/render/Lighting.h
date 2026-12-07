// 장면 조명: 방향광 하나, 위치가 있는 광원(점광원·스포트라이트) 여러 개, 반구(하늘·바닥) 앰비언트, 노출.
// 값만 담은 구조체라 ImGui 패널에 바로 연결할 수 있다.
#pragma once

#include <glm/vec3.hpp>

#include <cstddef>
#include <vector>

// 색은 모두 화면에 보이는 색(sRGB)으로 적는다. 렌더러가 선형으로 바꿔 셰이더에 넘긴다.
struct DirectionalLight {
    glm::vec3 direction{-0.5f, -1.0f, -0.35f};  // 빛이 나아가는 방향 (월드 공간, 정규화하지 않아도 된다)
    glm::vec3 color{1.0f, 0.97f, 0.92f};
    // 빛에 수직인 흰 면(albedo 1)이 color 만큼 밝아지는 세기를 1 로 센다.
    float intensity = 2.5f;
};

// 셰이더가 한 번에 받을 수 있는 위치 광원 수. pbr.frag 의 kMaxLocalLights 와 같아야 한다.
constexpr std::size_t kMaxLocalLights = 32;

// 그림자를 만드는 광원의 최대 수 (그림자 맵 장수). pbr.frag 의 kMaxShadowCasters 와 같아야 한다.
// 넘치는 광원은 그림자 없이 그린다.
constexpr std::size_t kMaxShadowCasters = 12;

// 원뿔 반각이 이 값이면 사방으로 퍼지는 점광원이다.
constexpr float kPointLightConeRadians = 3.14159265f;

// 위치가 있는 광원. 원뿔 반각이 kPointLightConeRadians 면 점광원, 그보다 작으면 스포트라이트다.
// 밝기는 거리 제곱에 반비례해 줄고(역제곱), rangeMeters 에서 0 이 되도록 부드럽게 끊긴다.
struct LocalLight {
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f,
                        0.0f};  // 스포트라이트가 비추는 방향 (정규화하지 않아도 된다). 점광원은 무시
    glm::vec3 color{1.0f};
    // 1 m 떨어진 곳에서 빛에 수직인 흰 면이 color 만큼 밝아지는 세기를 1 로 센다. d m 에서는 1/d² 배가 된다.
    // 예: 10 m 떨어진 곳을 방향광 세기 2 만큼 밝히려면 2 × 10² = 200.
    float intensity = 1.0f;
    float rangeMeters = 10.0f;
    // 원뿔 축에서 잰 반각. 안쪽 각 안은 최대 밝기, 바깥쪽 각까지 부드럽게 0 으로 줄어 경계가 계단처럼 보이지 않는다.
    float innerConeRadians = kPointLightConeRadians;
    float outerConeRadians = kPointLightConeRadians;
    // 광원 자체의 반지름. 0 이면 점. 크게 잡으면 형광등 패널처럼 매끈한 금속에 넓고 흐린 반사로 비친다
    // (작은 광원은 약한 빛도 금속의 한 점에 모여 반짝인다). 밝기의 거리 감쇠는 그대로 점광원처럼 계산한다.
    float sourceRadiusMeters = 0.0f;
    // 그림자를 만들지. 스포트라이트만 지원한다 (원뿔 하나를 그림자 맵 한 장에 담는다).
    // 원뿔이 넓을수록(약 80° 이상) 그림자 맵 해상도가 넓게 퍼져 그림자가 흐려진다.
    bool castsShadow = false;
};

// 앰비언트는 위(하늘)에서 오는 빛과 아래(바닥)에서 튀어 오는 빛을 노멀 방향에 따라 섞는다 (반구 조명).
// 금속은 퍼지는 빛이 없으므로, 앰비언트 반사(하늘이 비친 모습)가 없으면 그늘에서 새까맣게 보인다.
struct Lighting {
    DirectionalLight directional;
    std::vector<LocalLight> localLights;  // 최대 kMaxLocalLights 개. 넘치는 광원은 그리지 않는다
    // 모든 부품이 금속이라 밝기 대부분이 이 두 색의 반사에서 나온다. 어두우면 금속이 검게 보인다.
    glm::vec3 ambientSkyColor{0.80f, 0.82f, 0.86f};
    glm::vec3 ambientGroundColor{0.45f, 0.43f, 0.40f};
    // 톤 매핑 전에 곱하는 노출. 2 배면 한 스톱 밝다.
    float exposure = 1.35f;
};
