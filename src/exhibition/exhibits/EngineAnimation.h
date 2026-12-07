#pragma once

#include <glm/mat4x4.hpp>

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
    float rpm_ = 60.0f;
    float crankAngle_ = 0.0f;
};