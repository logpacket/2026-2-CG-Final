#include "exhibition/exhibits/EngineAnimation.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cmath>

namespace {

constexpr glm::vec3 kRotationAxis{0.0f, 0.0f, 1.0f};

// OBJ 모델의 회전 중심과 연결점
constexpr glm::vec3 kCrankshaftCenter{-0.108412f, -0.449726f, 0.0f};

constexpr glm::vec3 kCrankPin{-0.105838f, -1.193100f, -1.797948f};

constexpr glm::vec3 kPistonPin{-0.105838f, 0.577450f, -1.797948f};

constexpr glm::vec3 kCamshaftCenter{-0.466355f, 3.400704f, 0.0f};

constexpr glm::vec3 kSpringBase{-0.434871f, 3.045356f, 2.059865f};

constexpr float kSpringHeight = 0.506004f;
constexpr float kValveLift = 0.10f;

constexpr float kMinRpm = 10.0f;
constexpr float kMaxRpm = 180.0f;

glm::mat4 rotateAround(const glm::vec3& center, float angle)
{
    const glm::mat4 identity(1.0f);

    return glm::translate(identity, center) * glm::rotate(identity, angle, kRotationAxis) *
           glm::translate(identity, -center);
}

}  // namespace

EngineMotion calculateEngineMotion(float crankAngle)
{
    const glm::mat4 identity(1.0f);

    EngineMotion result;

    // 크랭크축, 플라이휠, 타이밍 기어 회전
    result.crankshaft = rotateAround(kCrankshaftCenter, crankAngle);

    const glm::vec3 crankPin = glm::vec3(result.crankshaft * glm::vec4(kCrankPin, 1.0f));

    // 커넥팅 로드의 길이를 유지하면서 피스톤 위치를 계산한다.
    const glm::vec3 originalRod = kPistonPin - kCrankPin;

    const float rodLengthSquared = originalRod.x * originalRod.x + originalRod.y * originalRod.y;

    const float horizontalDistance = kPistonPin.x - crankPin.x;

    const float verticalDistance =
        std::sqrt(std::max(0.0f, rodLengthSquared - horizontalDistance * horizontalDistance));

    const glm::vec3 pistonPin{kPistonPin.x, crankPin.y + verticalDistance, kPistonPin.z};

    // 피스톤과 피스톤 핀의 상하 왕복 운동
    result.piston = glm::translate(identity, pistonPin - kPistonPin);

    // 커넥팅 로드의 회전 및 위치 이동
    const glm::vec3 currentRod = pistonPin - crankPin;

    const float originalAngle = std::atan2(originalRod.y, originalRod.x);

    const float currentAngle = std::atan2(currentRod.y, currentRod.x);

    const float rodAngle = currentAngle - originalAngle;

    result.connectingRod = glm::translate(identity, crankPin) *
                           glm::rotate(identity, rodAngle, kRotationAxis) *
                           glm::translate(identity, -kCrankPin);

    // 4행정 엔진의 캠샤프트는 크랭크축의 절반 속도로 회전한다.
    const float camAngle = crankAngle * 0.5f;

    result.camshaft = rotateAround(kCamshaftCenter, camAngle);

    // 캠샤프트 회전에 따른 밸브 개폐 운동
    const float opening = std::clamp((-std::cos(camAngle) - 0.5f) * 2.0f, 0.0f, 1.0f);

    const float lift = kValveLift * opening * opening;

    result.valve = glm::translate(identity, glm::vec3(0.0f, -lift, 0.0f));

    // 밸브가 열릴 때 스프링을 압축한다.
    const float springScale = 1.0f - lift / kSpringHeight;

    result.valveSpring = glm::translate(identity, kSpringBase) *
                         glm::scale(identity, glm::vec3(1.0f, springScale, 1.0f)) *
                         glm::translate(identity, -kSpringBase);

    return result;
}

void EngineAnimation::start()
{
    running_ = true;
}

void EngineAnimation::stop()
{
    running_ = false;
    crankAngle_ = 0.0f;
}

void EngineAnimation::update(float deltaSeconds)
{
    if (!running_) {
        return;
    }

    const float angularVelocity = rpm_ * glm::two_pi<float>() / 60.0f;

    crankAngle_ += angularVelocity * deltaSeconds;

    crankAngle_ = std::fmod(crankAngle_, glm::two_pi<float>() * 2.0f);
}

void EngineAnimation::setRpm(float rpm)
{
    rpm_ = std::clamp(rpm, kMinRpm, kMaxRpm);
}

EngineMotion EngineAnimation::motion() const
{
    return calculateEngineMotion(crankAngle_);
}