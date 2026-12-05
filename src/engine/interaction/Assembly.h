// 부품의 조립 슬롯과 조립 관계를 정의한다.
#pragma once

#include "engine/scene/Transform.h"

#include <glm/vec3.hpp>

#include <string>

using PartId = std::string;

struct AssemblySlot {
    PartId partId;
    PartId parentId;
    Transform localTransform{};
    glm::vec3 explodeDirection{0.0f, 1.0f, 0.0f};
};