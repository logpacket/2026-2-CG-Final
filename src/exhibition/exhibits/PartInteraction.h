// 부품 조작: 왼쪽 버튼으로 부품을 골라 끌어 옮기고, 놓을 때 맞는 조립 슬롯이 있으면 붙인다. 자동 조립과 전체 분해도
// 여기서 시작한다. 무엇을 골랐는지, 끌다가 부딪혔는지를 화면 표시용으로 알려 준다.
#pragma once

#include "core/InputState.h"
#include "core/math/Aabb.h"
#include "core/math/Ray.h"
#include "engine/interaction/Assembly.h"
#include "engine/interaction/PartDragger.h"
#include "exhibition/exhibits/ExhibitSet.h"
#include "exhibition/exhibits/PartTween.h"

#include <cstddef>
#include <optional>
#include <vector>

class PartInteraction {
public:
    PartInteraction();

    void update(const InputState& input, const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap,
                float deltaSeconds);

    std::optional<std::size_t> selected() const { return selected_; }
    bool isBlocked() const { return isBlocked_; }
    bool isGrabbing() const { return dragger_.isGrabbing(); }
    bool isBusy() const { return autoAssembling_ || tween_.isRunning(); }
    const Assembly& assembly() const { return assembly_; }
    std::vector<std::size_t> heldIndices(const ExhibitSet& exhibits) const;

    void rememberInitialTransforms(const ExhibitSet& exhibits);
    void startAutoAssembly(ExhibitSet& exhibits, const Aabb& standBounds, bool avoidOverlap);
    void startDisassembly(ExhibitSet& exhibits);

    std::optional<Transform> previewTransform(const ExhibitSet& exhibits) const;

private:
    void grabUnderCursor(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap);
    void dragSelected(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap);
    void releaseSelected(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap);

    [[nodiscard]] bool startAssemblyAnimation(ExhibitSet& exhibits, std::size_t partIndex,
                                              std::size_t slotIndex, bool avoidOverlap);
    void updateAutoAssembly(ExhibitSet& exhibits, bool avoidOverlap);

    PartDragger dragger_;
    std::optional<std::size_t> selected_;
    bool isBlocked_ = false;

    Assembly assembly_;
    std::optional<std::size_t> candidateSlot_;

    PartTween tween_;
    std::vector<Transform> initialTransforms_;
    bool autoAssembling_ = false;
};
