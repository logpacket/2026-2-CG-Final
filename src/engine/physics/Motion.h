// 위치만 움직이는 간단한 물리: 중력으로 떨어지고, 부딪히면 튕기고, 바닥에 닿아 있으면 마찰로 느려지고, 질량에 따라 밀린다. 겹침 검사는 함수로 받아서 메시 없이 테스트할 수 있다.
#pragma once

#include <glm/vec3.hpp>

#include <functional>
#include <optional>

struct PhysicsSettings {
    float gravity = 9.8f;
    float restitution = 0.35f;
    float friction = 0.5f;
    float restSpeed = 0.3f;
    float maxSpeed = 20.0f;
    float maxStepMeters = 0.25f;
    float maxPushMassRatio = 3.0f;
    float maxPushSpeed = 3.0f;
};

struct Motion {
    glm::vec3 velocity{0.0f};
    bool isAwake = false;
};

// 주의: 겹침은 표면끼리 만나는지로만 판단하므로, maxStepMeters 는 가장 얇은 물체(부품 + 바닥판 두께)보다 작아야 뚫지 않는다.
void stepMotion(glm::vec3& position, Motion& motion, float deltaSeconds, const PhysicsSettings& settings,
                const std::function<bool(const glm::vec3&)>& collidesAt);

// 주의: 밀린 물체가 pusher 보다 maxPushMassRatio 배 넘게 무거우면 밀리지 않으므로 비어 있다. 그때는 벽처럼 막는다.
std::optional<glm::vec3> pushedVelocity(float pusherKg, float pushedKg, const glm::vec3& pusherVelocity,
                                        const PhysicsSettings& settings);
