// 마우스로 집은 부품을 바닥과 평행하게 옮길 위치를 계산한다. 부품 목록이나 GL 과 무관해서 혼자 테스트할 수 있다.
#pragma once

#include "core/math/Ray.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <optional>

class PartDragger {
public:
    // grabPointWorld 는 광선이 부품에 맞은 점, partPosition 은 그때의 부품 위치다.
    void grab(std::size_t index, const glm::vec3& grabPointWorld, const glm::vec3& partPosition);
    void release();

    std::optional<std::size_t> grabbedIndex() const { return index_; }

    // 커서 광선이 집은 점 높이의 수평면과 만나는 곳으로 부품을 옮길 위치. 부품의 y 는 그대로다.
    // 집은 부품이 없거나, 광선이 그 평면과 만나지 않으면(지평선 위를 가리킬 때) nullopt.
    std::optional<glm::vec3> dragTo(const Ray& cursorRay) const;

private:
    std::optional<std::size_t> index_;
    float grabHeight_ = 0.0f;
    // 부품 위치 - 집은 점. 커서를 따라가도 집은 곳이 커서 아래에 남는다.
    glm::vec3 offsetFromGrabPoint_{0.0f};
};
