// 마우스로 집은 부품을 바닥과 평행하게 옮길 위치를 계산한다. 부품 목록이나 GL 과 무관해서 혼자 테스트할 수 있다.
#pragma once

#include "core/math/Ray.h"

#include <glm/vec3.hpp>

#include <optional>

class PartDragger {
public:
    void grab(const glm::vec3& grabPointWorld, const glm::vec3& partPositionWorld);
    void release();

    bool isGrabbing() const { return isGrabbing_; }

    std::optional<glm::vec3> dragTo(const Ray& cursorRay) const;

private:
    bool isGrabbing_ = false;
    float grabHeight_ = 0.0f;
    glm::vec3 offsetFromGrabPoint_{0.0f};
};
