// 프로그램 본체: 창, ImGui, 렌더러와 전시 부품을 갖고 메인 루프를 돌린다.
#pragma once

#include "core/FrameTimer.h"
#include "core/InputState.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/interaction/CameraController.h"
#include "engine/platform/ImGuiLayer.h"
#include "engine/platform/Window.h"
#include "engine/render/Lighting.h"
#include "engine/render/Renderer.h"
#include "exhibition/exhibits/EngineAnimation.h"
#include "exhibition/exhibits/EngineAnimationMeshes.h"
#include "exhibition/exhibits/EngineXray.h"
#include "exhibition/exhibits/ExhibitSet.h"
#include "exhibition/exhibits/PartInteraction.h"
#include "exhibition/room/ExhibitionRoom.h"
#include "exhibition/room/RoomLighting.h"
#include "exhibition/ui/AssemblyPanel.h"
#include "exhibition/ui/DebugPanel.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>

#include <cstddef>
#include <vector>

// 확장: 카메라, 렌더러, 씬 같은 시스템은 멤버로 추가하고 run() 의 각 단계에서 호출한다.
// 주의: 멤버는 선언의 역순으로 소멸한다. GL 리소스를 가진 멤버는 반드시 window_ 보다 아래에 선언해야
//       GL 컨텍스트가 살아 있을 때 정리된다.
class App {
public:
    App();
    void run();

private:
    void update();
    void moveCamera(const InputState& input);
    void handleKeys();
    void render();
    void drawExhibits();
    void drawUi();
    void applyAssemblyRequests();
    InputState sceneInput() const;
    glm::vec2 moveAxes() const;
    float climbAxis() const;
    bool isRunning() const;
    Ray cursorRay(const InputState& input) const;
    Material displayMaterial(std::size_t index) const;
    void drawExhibit(std::size_t index, const Mesh& mesh, const Material& material, const glm::mat4& model);

    void renderAssemblyPreview();
    ui::AssemblyPanelInfo assemblyPanelInfo() const;
    std::vector<Transform> displayTransforms() const;

    // 부품을 옮기거나 조립하는 중도, 엔진이 도는 중도 아니다. 분해도를 펼치려면 이래야 한다.
    bool exhibitsAtRest() const;
    bool isShowingExplodedView() const;
    bool canStartEngine() const;

    Window window_;
    ImGuiLayer imgui_;
    FrameTimer timer_;
    Renderer renderer_;

    ExhibitionRoom room_;
    ExhibitSet exhibits_;  // room_ 보다 아래에 둔다: 받침대 높이를 room_ 에서 받아 부품을 놓는다

    CameraController cameraController_;
    PartInteraction partInteraction_;

    EngineAnimation engineAnimation_;
    EngineAnimationMeshes engineAnimationMeshes_;
    XrayFade xray_;

    Lighting lighting_;  // room_ 보다 아래에 둔다: 전시관 조명을 room_ 에서 받는다

    ui::DebugPanelSettings settings_;
    ui::AssemblyPanelSettings assemblySettings_;
    bool showUi_ = true;
    bool f1WasDown_ = false;
    bool xWasDown_ = false;
};
