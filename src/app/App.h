// 프로그램 본체: 창, ImGui, 렌더러와 전시 부품을 갖고 메인 루프를 돌린다.
#pragma once

#include "core/FrameTimer.h"
#include "core/InputState.h"
#include "core/math/Ray.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/Assembly.h"
#include "engine/interaction/PartDragger.h"
#include "engine/platform/ImGuiLayer.h"
#include "engine/platform/Window.h"
#include "engine/render/Lighting.h"
#include "engine/render/Renderer.h"
#include "engine/scene/OrbitCamera.h"
#include "exhibition/exhibits/Exhibits.h"
#include "exhibition/ui/AssemblyPanel.h"
#include "exhibition/ui/DebugPanel.h"

#include <cstddef>
#include <optional>
#include <vector>

// 확장: 카메라, 렌더러, 씬 같은 시스템은 멤버로 추가하고 run() 의 각 단계에서 호출한다.
// 주의: 멤버는 선언의 역순으로 소멸한다. GL 리소스를 가진 멤버는 반드시 window_ 보다 아래에 선언해야
//       GL 컨텍스트가 살아 있을 때 정리된다.
class App {
public:
    App();
    void run();

private:
    struct AssemblyAnimation {
        std::size_t exhibitIndex = 0;
        Transform start{};
        Transform target{};
    };

    void update();
    void handleKeys();
    void updateCamera(const InputState& input);
    void updateDrag(const InputState& input);
    void grabUnderCursor(const InputState& input);
    void updateAssemblyTransforms();

    [[nodiscard]] bool startAssemblyAnimation(std::size_t exhibitIndex, std::size_t slotIndex);

    void updateAssemblyAnimation();

    void startAutoAssembly();
    void updateAutoAssembly();
    void startDisassembly();

    void render();
    void drawUi();

    ui::AssemblyPanelInfo assemblyPanelInfo() const;
    std::vector<Transform> explodedDisplayTransforms() const;

    Ray cursorRay(const InputState& input) const;
    std::optional<std::size_t> findAssemblyCandidate(const Ray& ray) const;

    std::optional<Transform> assemblyPreviewTransform() const;
    void renderAssemblyPreview();

    Window window_;
    ImGuiLayer imgui_;
    FrameTimer timer_;
    Renderer renderer_;
    Mesh floor_;
    std::vector<Exhibit> exhibits_;
    std::vector<Transform> initialExhibitTransforms_;

    OrbitCamera orbitCamera_;
    bool orbiting_ = false;
    PartDragger dragger_;
    std::optional<std::size_t> selected_;

    Assembly assembly_;
    std::optional<std::size_t> candidateSlot_;

    std::vector<AssemblyAnimation> assemblyAnimations_;
    float assemblyElapsedSeconds_ = 0.0f;
    bool autoAssembling_ = false;

    Lighting lighting_;

    ui::DebugPanelSettings settings_;
    ui::AssemblyPanelSettings assemblySettings_;

    bool showUi_ = true;
    bool f1WasDown_ = false;
};