// 부품의 조립 상태와 계층적 변환을 관리한다.
#include "engine/interaction/Assembly.h"

void Assembly::setSlots(const std::vector<AssemblySlot>& slots)
{
    slots_ = slots;
    attachments_.clear();
}

const std::vector<AssemblySlot>& Assembly::slots() const
{
    return slots_;
}

bool Assembly::isAttached(const PartId& partId) const
{
    return attachments_.find(partId) != attachments_.end();
}

bool Assembly::isSlotOccupied(std::size_t slotIndex) const
{
    for (const auto& attachment : attachments_) {
        if (attachment.second == slotIndex) {
            return true;
        }
    }
    return false;
}

std::optional<std::size_t> Assembly::attachedSlot(const PartId& partId) const
{
    const auto attachment = attachments_.find(partId);
    if (attachment == attachments_.end()) {
        return std::nullopt;
    }
    return attachment->second;
}

bool Assembly::attach(const PartId& partId, std::size_t slotIndex)
{
    if (slotIndex >= slots_.size() || isAttached(partId) || isSlotOccupied(slotIndex)) {
        return false;
    }

    const AssemblySlot& slot = slots_[slotIndex];

    if (partId.empty() || slot.parentId.empty() || slot.partId != partId || slot.parentId == partId) {
        return false;
    }

    // 부모와 자식 사이에 순환 관계가 생기는 것을 방지한다.
    if (rootOf(slot.parentId) == partId) {
        return false;
    }

    return attachments_.emplace(partId, slotIndex).second;
}

bool Assembly::detach(const PartId& partId)
{
    return attachments_.erase(partId) != 0;
}

PartId Assembly::rootOf(const PartId& partId) const
{
    PartId root = partId;
    auto attachment = attachments_.find(root);

    while (attachment != attachments_.end()) {
        root = slots_[attachment->second].parentId;
        attachment = attachments_.find(root);
    }

    return root;
}

std::vector<PartId> Assembly::membersOf(const PartId& partId) const
{
    const PartId root = rootOf(partId);
    std::vector<PartId> members{root};

    for (const auto& attachment : attachments_) {
        if (rootOf(attachment.first) == root) {
            members.push_back(attachment.first);
        }
    }

    return members;
}

std::optional<Transform> Assembly::worldTransform(const PartId& partId,
                                                  const std::map<PartId, Transform>& transforms) const
{
    const std::optional<std::size_t> slotIndex = attachedSlot(partId);

    if (!slotIndex.has_value()) {
        const auto transform = transforms.find(partId);
        if (transform == transforms.end()) {
            return std::nullopt;
        }
        return transform->second;
    }

    const AssemblySlot& slot = slots_[*slotIndex];

    const std::optional<Transform> parentTransform = worldTransform(slot.parentId, transforms);

    if (!parentTransform.has_value()) {
        return std::nullopt;
    }

    return composeTransforms(*parentTransform, slot.localTransform);
}