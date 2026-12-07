#include "exhibition/exhibits/PartTween.h"

#include <glm/common.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <utility>

void PartTween::start(std::vector<PartMove> moves)
{
    moves_ = std::move(moves);
    elapsedSeconds_ = 0.0f;
}

std::vector<PartPose> PartTween::update(float deltaSeconds)
{
    elapsedSeconds_ += std::max(deltaSeconds, 0.0f);
    const float progress = glm::clamp(elapsedSeconds_ / kPartTweenSeconds, 0.0f, 1.0f);
    const float t = glm::smoothstep(0.0f, 1.0f, progress);

    std::vector<PartPose> poses;
    poses.reserve(moves_.size());
    for (const PartMove& move : moves_) {
        if (progress >= 1.0f) {
            poses.push_back({move.index, move.target});
            continue;
        }
        Transform transform;
        transform.position = glm::mix(move.start.position, move.target.position, t);
        transform.rotation = glm::slerp(move.start.rotation, move.target.rotation, t);
        transform.scale = glm::mix(move.start.scale, move.target.scale, t);
        poses.push_back({move.index, transform});
    }

    if (progress >= 1.0f) {
        moves_.clear();
        elapsedSeconds_ = 0.0f;
    }
    return poses;
}
