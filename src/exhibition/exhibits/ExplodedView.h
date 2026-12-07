// 분해도: 조립된 부품을 슬롯마다 정한 방향으로, 같은 방향으로 펼친 부품과 겹치지 않게 띄운 표시 위치를 계산한다.
#pragma once

#include "engine/interaction/Assembly.h"
#include "engine/scene/SceneObject.h"
#include "engine/scene/Transform.h"

#include <vector>

// partIds[i] 가 objects[i] 의 부품 ID 다. amount 는 0(조립된 그대로) ~ 1(다 펼침).
// 주의: 펼친 조립체는 원래 가장 낮던 높이 아래로 내려가지 않도록 통째로 들어 올린다.
std::vector<Transform> explodedTransforms(const std::vector<SceneObject>& objects,
                                          const std::vector<PartId>& partIds, const Assembly& assembly,
                                          float amount);
