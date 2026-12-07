// 마우스·키보드 입력으로 1인칭 시점을 움직인다: 오른쪽 버튼 드래그로 고개를 돌리고, moveAxes 로 걷고, climbAxis 로 오르내린다.
#pragma once

#include "core/InputState.h"
#include "core/math/CircleCollision.h"
#include "engine/interaction/CameraCollision.h"
#include "engine/scene/Camera.h"
#include "engine/scene/FirstPersonCamera.h"
#include "engine/scene/SceneObject.h"

#include <glm/vec2.hpp>

#include <limits>
#include <utility>
#include <vector>

// 주의: 전시관 바닥이 y = 0 이라고 본다 (ExhibitionRoom 이 바닥판 윗면을 0 에 맞춘다).
constexpr float kLowestEyeMeters = 1.5f;
constexpr float kCeilingHeadroomMeters = 6.0f;

class CameraController {
public:
    CameraController();

    void update(const InputState& input, const glm::vec2& moveAxes, float climbAxis, bool isRunning,
                float deltaSeconds, const std::vector<const SceneObject*>& obstacles);

    // 걸을 때 부딪히는 벽·장애물 (바닥 평면). 정하지 않으면 아무 데나 지나간다.
    void setColliders(CircleColliders colliders) { colliders_ = std::move(colliders); }
    void setCollisionEnabled(bool enabled) { collisionEnabled_ = enabled; }
    void setCeiling(float ceilingMeters) { ceilingMeters_ = ceilingMeters; }

    Camera camera() const { return firstPerson_.camera(); }
    const FirstPersonCamera& firstPerson() const { return firstPerson_; }
    const CameraBody& body() const { return body_; }

private:
    FirstPersonCamera firstPerson_;
    CircleColliders colliders_;
    CameraBody body_;
    bool collisionEnabled_ = true;
    float ceilingMeters_ = std::numeric_limits<float>::infinity();
    bool isTurning_ = false;
};
