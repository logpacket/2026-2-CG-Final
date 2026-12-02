// 마우스·키보드 입력으로 시점을 움직인다: 오른쪽 버튼 드래그로 회전, 휠로 확대·축소, panAxes 로 이동.
#pragma once

#include "core/InputState.h"
#include "engine/scene/Camera.h"
#include "engine/scene/OrbitCamera.h"

#include <glm/vec2.hpp>

// 확장: 다른 조작 방식(1인칭 이동 등)이 필요하면 같은 모양의 클래스를 만들어 App 에서 바꿔 끼운다.
class CameraController {
public:
    // input 은 UI 가 가져간 입력을 걸러 낸 값이다 (withoutNewMouseInput).
    // panAxes 는 x 가 화면 오른쪽, y 가 화면 안쪽 방향이고 각각 -1 ~ 1 이다.
    void update(const InputState& input, const glm::vec2& panAxes, float deltaSeconds);

    Camera camera() const { return orbit_.camera(); }
    const OrbitCamera& orbit() const { return orbit_; }

private:
    OrbitCamera orbit_;
    bool isOrbiting_ = false;  // 장면에서 시작한 오른쪽 버튼 드래그 중이다
};
