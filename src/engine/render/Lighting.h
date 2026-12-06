// 장면 조명: 방향광 하나와 반구(하늘·바닥) 앰비언트, 노출. 값만 담은 구조체라 ImGui 패널에 바로 연결할 수 있다.
#pragma once

#include <glm/vec3.hpp>

// 색은 모두 화면에 보이는 색(sRGB)으로 적는다. 렌더러가 선형으로 바꿔 셰이더에 넘긴다.
struct DirectionalLight {
    glm::vec3 direction{-0.5f, -1.0f, -0.35f};  // 빛이 나아가는 방향 (월드 공간, 정규화하지 않아도 된다)
    glm::vec3 color{1.0f, 0.97f, 0.92f};
    // 빛에 수직인 흰 면(albedo 1)이 color 만큼 밝아지는 세기를 1 로 센다.
    float intensity = 2.5f;
};

// 앰비언트는 위(하늘)에서 오는 빛과 아래(바닥)에서 튀어 오는 빛을 노멀 방향에 따라 섞는다 (반구 조명).
// 금속은 퍼지는 빛이 없으므로, 앰비언트 반사(하늘이 비친 모습)가 없으면 그늘에서 새까맣게 보인다.
struct Lighting {
    DirectionalLight directional;
    // 모든 부품이 금속이라 밝기 대부분이 이 두 색의 반사에서 나온다. 어두우면 금속이 검게 보인다.
    glm::vec3 ambientSkyColor{0.80f, 0.82f, 0.86f};
    glm::vec3 ambientGroundColor{0.45f, 0.43f, 0.40f};
    // 톤 매핑 전에 곱하는 노출. 2 배면 한 스톱 밝다.
    float exposure = 1.35f;
};
