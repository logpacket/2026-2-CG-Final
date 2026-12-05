// 마우스·키보드 입력으로 시점을 움직인다: 오른쪽 버튼 드래그로 회전, 휠로 확대·축소, panAxes 로 이동.
#pragma once

#include "core/InputState.h"
#include "engine/scene/Camera.h"
#include "engine/scene/OrbitCamera.h"

#include <glm/vec2.hpp>

class CameraController {
public:
    void update(const InputState& input, const glm::vec2& panAxes, float deltaSeconds);

    Camera camera() const { return orbit_.camera(); }
    const OrbitCamera& orbit() const { return orbit_; }

private:
    OrbitCamera orbit_;
    bool isOrbiting_ = false;
};
