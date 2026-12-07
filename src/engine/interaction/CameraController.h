// 마우스·키보드 입력으로 1인칭 시점을 움직인다: 오른쪽 버튼 드래그로 고개를 돌리고, moveAxes 로 걷는다.
#pragma once

#include "core/InputState.h"
#include "core/math/CircleCollision.h"
#include "engine/scene/Camera.h"
#include "engine/scene/FirstPersonCamera.h"

#include <glm/vec2.hpp>

#include <utility>

class CameraController {
public:
    CameraController();

    void update(const InputState& input, const glm::vec2& moveAxes, bool isRunning, float deltaSeconds);

    // 걸을 때 부딪히는 벽·장애물 (바닥 평면). 정하지 않으면 아무 데나 지나간다.
    void setColliders(CircleColliders colliders) { colliders_ = std::move(colliders); }

    Camera camera() const { return firstPerson_.camera(); }
    const FirstPersonCamera& firstPerson() const { return firstPerson_; }

private:
    FirstPersonCamera firstPerson_;
    CircleColliders colliders_;
    bool isTurning_ = false;
};
