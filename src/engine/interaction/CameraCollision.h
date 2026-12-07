// 1인칭 카메라의 몸을 세로로 선 캡슐로 보고, 바닥과 평행하게 걸을 때 물체를 뚫지 않고 표면을 따라 미끄러지게 한다.
#pragma once

#include "core/math/Capsule.h"
#include "core/math/CircleCollision.h"
#include "engine/scene/SceneObject.h"

#include <glm/vec3.hpp>

#include <vector>

struct CameraBody {
    float radiusMeters = 0.5f;
    float footClearanceMeters = 0.3f;
};

Capsule cameraBodyAt(const glm::vec3& eye, const CameraBody& body);

// 주의: 바닥·천장처럼 거의 수평인 면과 뒷면(물체 안쪽에서 본 면)은 막지 않는다. 그래서 바닥 위를 걷고,
//       물체 안에 갇히면 걸어 나올 수 있다.
glm::vec3 moveCameraBody(const glm::vec3& from, const glm::vec3& to, const CameraBody& body,
                         const std::vector<const SceneObject*>& obstacles,
                         const CircleColliders& circles = {});
