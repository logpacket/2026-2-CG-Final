// 부품 여러 개를 시작 자세에서 목표 자세로 같은 시간 동안 부드럽게 옮긴다 (조립·분해 애니메이션).
#pragma once

#include "engine/scene/Transform.h"

#include <cstddef>
#include <vector>

constexpr float kPartTweenSeconds = 0.3f;

struct PartMove {
    std::size_t index = 0;
    Transform start{};
    Transform target{};
};

struct PartPose {
    std::size_t index = 0;
    Transform transform{};
};

class PartTween {
public:
    void start(std::vector<PartMove> moves);
    bool isRunning() const { return !moves_.empty(); }

    // 시간을 진행하고 이번 프레임의 자세를 돌려준다. 끝나는 프레임에는 목표 자세를 돌려주고 멈춘다.
    std::vector<PartPose> update(float deltaSeconds);

private:
    std::vector<PartMove> moves_;
    float elapsedSeconds_ = 0.0f;
};
