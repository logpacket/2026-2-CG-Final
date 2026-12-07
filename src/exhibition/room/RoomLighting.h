// 전시관 조명 배치: 받침대마다 위에서 비추는 스포트라이트, 천장 조명(아래로 넓게 퍼지는 스포트라이트),
// 약하게 줄인 방향광·앰비언트. 광원 높이는 전시관 모델 높이에서 정하므로 모델이 바뀌어도 따라간다.
#pragma once

#include "engine/render/Lighting.h"

// 높이는 모두 바닥(y = 0) 기준이다.
Lighting roomLighting(float ceilingMeters, float partsStandTopMeters, float engineStandTopMeters);
