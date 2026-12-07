// 스포트라이트 그림자 맵에 쓰는 계산: 광원 시점 행렬과, 물체가 광원 원뿔에 들어오는지 판정. GL 없이 테스트한다.
#pragma once

#include "engine/render/Lighting.h"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

// 스포트라이트 시점의 뷰 · 투영 행렬. 그림자 맵을 그릴 때와 읽을 때 같은 행렬을 쓴다.
// 화면 범위는 바깥쪽 원뿔을 조금 넉넉히 덮고, 깊이 범위는 [영향 거리 × kShadowNearPerRange, 영향 거리] 다.
// 주의: near 를 크게 잡아 깊이 정밀도를 얻는다. 광원에서 near 보다 가까운 물체는 그림자를 드리우지 않는다
//       (전시관 스포트라이트는 천장에 있고 물체는 바닥 근처라 문제없다).
glm::mat4 spotShadowViewProjection(const LocalLight& light);

// 그림자 맵 한 텍셀이 광원에서 1 m 떨어진 곳에서 덮는 길이. 거리를 곱하면 그 거리에서의 텍셀 크기(m)가 된다.
float spotShadowTexelAngle(const LocalLight& light, int shadowMapSize);

// 중심 center, 반지름 radius 인 구가 스포트라이트 원뿔(영향 거리 안)에 조금이라도 걸치는지. 넉넉하게(보수적으로) 판정한다.
// 원뿔 밖 물체는 그 광원의 빛을 가리지 못하므로 그림자 맵에 그리지 않아도 된다.
bool sphereTouchesSpotCone(const glm::vec3& center, float radius, const LocalLight& light);
