// 왼쪽 버튼으로 부품을 골라 전시관 바닥 위에서 끌어 옮긴다. 무엇을 골랐는지, 끌다가 부딪혔는지를 화면 표시용으로 알려 준다.
#pragma once

#include "core/InputState.h"
#include "core/math/Ray.h"
#include "engine/interaction/Assembly.h"
#include "engine/interaction/PartDragger.h"
#include "exhibition/exhibits/ExhibitSet.h"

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
    bool isBusy() const { return autoAssembling_ || !assemblyAnimations_.empty(); }
    const Assembly& assembly() const { return assembly_; }
    std::vector<std::size_t> heldIndices(const ExhibitSet& exhibits) const;

    void rememberInitialTransforms(const ExhibitSet& exhibits);
    void startAutoAssembly(ExhibitSet& exhibits, const Aabb& standBounds, bool avoidOverlap);
    void startDisassembly(ExhibitSet& exhibits);

    std::optional<Transform> previewTransform(const ExhibitSet& exhibits) const;

private:
    struct AssemblyAnimation {
        std::size_t exhibitIndex = 0;
        Transform start{};
        Transform target{};
    };

    void grabUnderCursor(const Ray& cursorRay, ExhibitSet& exhibits, bool avoidOverlap);

    std::optional<std::size_t> findAssemblyCandidate(const Ray& cursorRay, const ExhibitSet& exhibits) const;

    std::optional<std::vector<Transform>> assemblyTargetTransforms(const ExhibitSet& exhibits) const;

    [[nodiscard]] bool startAssemblyAnimation(ExhibitSet& exhibits, bool avoidOverlap);
    void updateAssemblyAnimation(ExhibitSet& exhibits, float deltaSeconds);
    void updateAutoAssembly(ExhibitSet& exhibits, bool avoidOverlap);

    PartDragger dragger_;
    std::optional<std::size_t> selected_;
    bool isBlocked_ = false;

    Assembly assembly_;
    std::optional<std::size_t> candidateSlot_;

    std::vector<AssemblyAnimation> assemblyAnimations_;
    float assemblyElapsedSeconds_ = 0.0f;
    std::vector<Transform> initialTransforms_;
    bool autoAssembling_ = false;
};
