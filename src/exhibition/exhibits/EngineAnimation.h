// 엔진 구동 애니메이션: 크랭크 각도에서 구동 부품의 변환 행렬을 계산한다. GL 없이 테스트한다.
#pragma once

#include <glm/mat4x4.hpp>

constexpr float kMinEngineRpm = 10.0f;
constexpr float kMaxEngineRpm = 180.0f;
constexpr float kDefaultEngineRpm = 60.0f;

// 모델 좌표계 기준. 부품의 모델 행렬 오른쪽에 곱한다.
struct EngineMotion {
    glm::mat4 crankshaft{1.0f};
    glm::mat4 piston{1.0f};
    glm::mat4 connectingRod{1.0f};
    glm::mat4 camshaft{1.0f};
    glm::mat4 valve{1.0f};
    glm::mat4 valveSpring{1.0f};
};

EngineMotion calculateEngineMotion(float crankAngle);

class EngineAnimation {
public:
    void start();
    void stop();
    void update(float deltaSeconds);

    void setRpm(float rpm);

    bool isRunning() const { return running_; }
    float rpm() const { return rpm_; }

    EngineMotion motion() const;

private:
    bool running_ = false;
    float rpm_ = kDefaultEngineRpm;
    float crankAngle_ = 0.0f;
};
