#include "exhibition/exhibits/EngineAnimation.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cmath>

namespace {

constexpr glm::vec3 kRotationAxis{0.0f, 0.0f, 1.0f};

constexpr glm::vec3 kCrankshaftCenter{-0.108412f, -0.449726f, 0.0f};

constexpr glm::vec3 kCrankPin{-0.105838f, -1.193100f, -1.797948f};

constexpr glm::vec3 kPistonPin{-0.105838f, 0.577450f, -1.797948f};

constexpr glm::vec3 kCamshaftCenter{-0.466355f, 3.400704f, 0.0f};

constexpr glm::vec3 kSpringBase{-0.434871f, 3.045356f, 2.059865f};

constexpr float kSpringHeight = 0.506004f;
constexpr float kValveLift = 0.10f;

constexpr float kMinRpm = 10.0f;
constexpr float kMaxRpm = 180.0f;

glm::mat4 translation(const glm::vec3& offset)
{
    return glm::translate(glm::mat4(1.0f), offset);
}

glm::mat4 rotateAround(const glm::vec3& center, float angle)
{
    const glm::mat4 identity(1.0f);

    return glm::translate(identity, center) * glm::rotate(identity, angle, kRotationAxis) *
           glm::translate(identity, -center);
}

glm::mat4 springTransform(float lift)
{
    const float springScale = 1.0f - lift / kSpringHeight;

    return translation(kSpringBase) * glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, springScale, 1.0f)) *
           translation(-kSpringBase);
}

float wrapCycle(float angle)
{
    const float cycle = 4.0f * glm::pi<float>();

    const float wrapped = std::fmod(angle, cycle);

    return wrapped < 0.0f ? wrapped + cycle : wrapped;
}

float valveOpening(float crankAngle, float firingPhase, bool secondBank)
{
    const float pi = glm::pi<float>();

    // 피스톤의 초기 하사점과 점화 위상을 고려한다.
    const float cycleAngle = wrapCycle(crankAngle + pi - firingPhase);

    // 첫 번째 밸브 열은 흡기, 두 번째 밸브 열은 배기로 사용한다.
    const float openingStart = secondBank ? pi : 2.0f * pi;

    const float openingEnd = openingStart + pi;

    if (cycleAngle <= openingStart || cycleAngle >= openingEnd) {
        return 0.0f;
    }

    const float progress = (cycleAngle - openingStart) / pi;

    const float opening = std::sin(progress * pi);

    return opening * opening;
}

}  // namespace

EngineMotion calculateEngineMotion(float crankAngle)
{
    const glm::mat4 identity(1.0f);

    EngineMotion result;

    result.crankshaft = rotateAround(kCrankshaftCenter, crankAngle);

    const glm::vec3 crankPin = glm::vec3(result.crankshaft * glm::vec4(kCrankPin, 1.0f));

    const glm::vec3 originalRod = kPistonPin - kCrankPin;

    const float rodLengthSquared = originalRod.x * originalRod.x + originalRod.y * originalRod.y;

    const float horizontalDistance = kPistonPin.x - crankPin.x;

    const float verticalDistance =
        std::sqrt(std::max(0.0f, rodLengthSquared - horizontalDistance * horizontalDistance));

    const glm::vec3 pistonPin{kPistonPin.x, crankPin.y + verticalDistance, kPistonPin.z};

    result.piston = translation(pistonPin - kPistonPin);

    const glm::vec3 currentRod = pistonPin - crankPin;

    const float originalAngle = std::atan2(originalRod.y, originalRod.x);

    const float currentAngle = std::atan2(currentRod.y, currentRod.x);

    const float rodAngle = currentAngle - originalAngle;

    result.connectingRod =
        translation(crankPin) * glm::rotate(identity, rodAngle, kRotationAxis) * translation(-kCrankPin);

    const float camAngle = crankAngle * 0.5f;

    result.camshaft = rotateAround(kCamshaftCenter, camAngle);

    const float opening = std::clamp((-std::cos(camAngle) - 0.5f) * 2.0f, 0.0f, 1.0f);

    const float lift = kValveLift * opening * opening;

    result.valve = translation(glm::vec3(0.0f, -lift, 0.0f));

    result.valveSpring = springTransform(lift);

    return result;
}

InlineFourEngineMotion calculateInlineFourEngineMotion(float crankAngle)
{
    InlineFourEngineMotion result;

    result.crankshaft = rotateAround(kCrankshaftCenter, crankAngle);

    // 실린더별 배치 좌표와 회전 위상을 적용한다.
    for (std::size_t i = 0; i < engine_layout::kCylinders.size(); ++i) {

        const auto& placement = engine_layout::kCylinders[i];

        const float cylinderAngle = crankAngle + placement.crankPhase;

        const EngineMotion motion = calculateEngineMotion(cylinderAngle);

        const glm::mat4 offset = translation(glm::vec3(0.0f, 0.0f, placement.zOffset));

        result.cylinders[i].piston = offset * motion.piston;

        result.cylinders[i].connectingRod = offset * motion.connectingRod;
    }

    // 캠샤프트 2개를 크랭크축의 절반 속도로 회전시킨다.
    const glm::mat4 camRotation = rotateAround(kCamshaftCenter, crankAngle * 0.5f);

    for (std::size_t i = 0; i < engine_layout::kCamshaftOffsets.size(); ++i) {

        result.camshafts[i] = translation(engine_layout::kCamshaftOffsets[i]) * camRotation;
    }

    // 점화 플러그는 구동 중에도 고정된 위치를 유지한다.
    for (std::size_t i = 0; i < engine_layout::kSparkPlugOffsets.size(); ++i) {

        result.sparkPlugs[i] = translation(engine_layout::kSparkPlugOffsets[i]);
    }

    // 실린더별 흡기 및 배기 위상에 따라 밸브를 구동한다.
    for (std::size_t i = 0; i < engine_layout::kValves.size(); ++i) {

        const auto& placement = engine_layout::kValves[i];

        const auto& cylinder = engine_layout::kCylinders[placement.cylinder];

        const float opening = valveOpening(crankAngle, cylinder.firingPhase, placement.secondBank);

        const float lift = kValveLift * opening;

        const glm::mat4 offset = translation(placement.offset);

        result.valves[i].valve = offset * translation(glm::vec3(0.0f, -lift, 0.0f));

        result.valves[i].spring = offset * springTransform(lift);
    }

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

    crankAngle_ = wrapCycle(crankAngle_);
}

void EngineAnimation::setRpm(float rpm)
{
    rpm_ = std::clamp(rpm, kMinRpm, kMaxRpm);
}

EngineMotion EngineAnimation::motion() const
{
    return calculateEngineMotion(crankAngle_);
}

InlineFourEngineMotion EngineAnimation::inlineFourMotion() const
{
    return calculateInlineFourEngineMotion(crankAngle_);
}