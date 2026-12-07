// 부품의 조립 슬롯과 조립 관계를 정의한다.
#pragma once

#include "core/math/Aabb.h"
#include "engine/scene/Transform.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

using PartId = std::string;

struct AssemblySlot {
    PartId partId;
    PartId parentId;
    Transform localTransform{};
    glm::vec3 explodeDirection{0.0f, 1.0f, 0.0f};
};

class Assembly {
public:
    void setSlots(const std::vector<AssemblySlot>& slots);

    const std::vector<AssemblySlot>& slots() const;

    bool isAttached(const PartId& partId) const;
    bool isSlotOccupied(std::size_t slotIndex) const;
    std::size_t attachedCount() const { return attachments_.size(); }
    bool isComplete() const { return !slots_.empty() && attachments_.size() == slots_.size(); }
    // 아직 슬롯에 붙지 않은 부품. 슬롯 순서대로다.
    std::vector<PartId> unattachedParts() const;

    std::optional<std::size_t> attachedSlot(const PartId& partId) const;

    [[nodiscard]] bool attach(const PartId& partId, std::size_t slotIndex);
    [[nodiscard]] bool detach(const PartId& partId);

    PartId rootOf(const PartId& partId) const;

    std::vector<PartId> membersOf(const PartId& partId) const;

    std::optional<Transform> worldTransform(const PartId& partId,
                                            const std::map<PartId, Transform>& transforms) const;

    std::optional<std::size_t> findCandidateSlot(const PartId& partId, const glm::vec2& cursorXZ,
                                                 const std::map<PartId, Transform>& transforms,
                                                 const std::map<PartId, Aabb>& localBounds) const;

private:
    std::vector<AssemblySlot> slots_;
    std::map<PartId, std::size_t> attachments_;
};