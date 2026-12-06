// 마우스·키보드 입력으로 1인칭 시점을 움직인다: 오른쪽 버튼 드래그로 고개를 돌리고, moveAxes 로 걷는다.
#pragma once

#include "core/InputState.h"
#include "engine/scene/Camera.h"
#include "engine/scene/FirstPersonCamera.h"

#include <glm/vec2.hpp>

class CameraController {
public:
    CameraController();

    void update(const InputState& input, const glm::vec2& moveAxes, bool isRunning, float deltaSeconds);

    Camera camera() const { return firstPerson_.camera(); }
    const FirstPersonCamera& firstPerson() const { return firstPerson_; }

private:
    FirstPersonCamera firstPerson_;
    bool isTurning_ = false;
};
