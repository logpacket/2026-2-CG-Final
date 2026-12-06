#include "engine/physics/Motion.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace {

using CollisionTest = std::function<bool(const glm::vec3&)>;

constexpr float kContactToleranceMeters = 0.005f;
constexpr int kMaxContactSearchSteps = 8;
constexpr int kMaxSubsteps = 16;
constexpr int kVerticalAxis = 1;
constexpr std::array<int, 2> kHorizontalAxes{0, 2};

glm::vec3 lastFreePoint(const glm::vec3& from, const glm::vec3& to, const CollisionTest& collidesAt)
{
    const float distance = glm::distance(from, to);
    float free = 0.0f;
    float blocked = 1.0f;
    for (int i = 0; i < kMaxContactSearchSteps && (blocked - free) * distance > kContactToleranceMeters;
         ++i) {
        const float middle = 0.5f * (free + blocked);
        if (collidesAt(glm::mix(from, to, middle))) {
            blocked = middle;
        } else {
            free = middle;
        }
    }
    return glm::mix(from, to, free);
}

bool moveAlongAxis(glm::vec3& position, glm::vec3& velocity, int axis, float seconds,
                   const PhysicsSettings& settings, const CollisionTest& collidesAt)
{
    if (velocity[axis] == 0.0f) {
        return false;
    }
    glm::vec3 target = position;
    target[axis] += velocity[axis] * seconds;
    if (!collidesAt(target)) {
        position = target;
        return false;
    }
    position = lastFreePoint(position, target, collidesAt);
    velocity[axis] *= -settings.restitution;
    if (std::abs(velocity[axis]) < settings.restSpeed) {
        velocity[axis] = 0.0f;
    }
    return true;
}

void applyFriction(glm::vec3& velocity, float seconds, const PhysicsSettings& settings)
{
    const glm::vec2 horizontal(velocity.x, velocity.z);
    const float speed = glm::length(horizontal);
    if (speed == 0.0f) {
        return;
    }
    const float slowed = std::max(0.0f, speed - settings.friction * settings.gravity * seconds);
    const glm::vec2 result = horizontal * (slowed / speed);
    velocity.x = result.x;
    velocity.z = result.y;
}

void limitSpeed(glm::vec3& velocity, float maxSpeed)
{
    const float speed = glm::length(velocity);
    if (speed > maxSpeed) {
        velocity *= maxSpeed / speed;
    }
}

}  // namespace

void stepMotion(glm::vec3& position, Motion& motion, float deltaSeconds, const PhysicsSettings& settings,
                const CollisionTest& collidesAt)
{
    if (!motion.isAwake || deltaSeconds <= 0.0f) {
        return;
    }
    const float travel = (glm::length(motion.velocity) + settings.gravity * deltaSeconds) * deltaSeconds;
    const int substeps =
        std::clamp(static_cast<int>(std::ceil(travel / settings.maxStepMeters)), 1, kMaxSubsteps);
    const float seconds = deltaSeconds / static_cast<float>(substeps);

    bool isGrounded = false;
    for (int i = 0; i < substeps; ++i) {
        motion.velocity.y -= settings.gravity * seconds;
        limitSpeed(motion.velocity, settings.maxSpeed);
        const bool isFalling = motion.velocity.y < 0.0f;
        if (moveAlongAxis(position, motion.velocity, kVerticalAxis, seconds, settings, collidesAt) &&
            isFalling) {
            isGrounded = true;
        }
        for (const int axis : kHorizontalAxes) {
            moveAlongAxis(position, motion.velocity, axis, seconds, settings, collidesAt);
        }
        if (isGrounded) {
            applyFriction(motion.velocity, seconds, settings);
        }
    }
    if (isGrounded && glm::length(motion.velocity) < settings.restSpeed) {
        motion = Motion{};
    }
}

std::optional<glm::vec3> pushedVelocity(float pusherKg, float pushedKg, const glm::vec3& pusherVelocity,
                                        const PhysicsSettings& settings)
{
    if (pusherKg <= 0.0f || pushedKg > settings.maxPushMassRatio * pusherKg) {
        return std::nullopt;
    }
    glm::vec3 velocity = pusherVelocity * ((1.0f + settings.restitution) * pusherKg / (pusherKg + pushedKg));
    limitSpeed(velocity, settings.maxPushSpeed);
    return velocity;
}
