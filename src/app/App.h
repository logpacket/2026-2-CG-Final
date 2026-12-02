// 프로그램 본체: 창, ImGui, 렌더러와 전시 부품을 갖고 메인 루프를 돌린다.
#pragma once

#include "core/FrameTimer.h"
#include "core/InputState.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/CameraController.h"
#include "engine/platform/ImGuiLayer.h"
#include "engine/platform/Window.h"
#include "engine/render/Lighting.h"
#include "engine/render/Renderer.h"
#include "exhibition/exhibits/ExhibitSet.h"
#include "exhibition/exhibits/PartInteraction.h"
#include "exhibition/ui/DebugPanel.h"

#include <glm/vec2.hpp>

#include <cstddef>

// 확장: 새 상호작용(회전, 조립)은 CameraController, PartInteraction 처럼 입력을 받는 클래스로 만들어
//       멤버로 두고 update() 에서 부른다. App 은 입력을 모아 나눠 주고 결과를 그리기만 한다.
// 주의: 멤버는 선언의 역순으로 소멸한다. GL 리소스를 가진 멤버는 반드시 window_ 보다 아래에 선언해야
//       GL 컨텍스트가 살아 있을 때 정리된다.
class App {
public:
    App();
    void run();

private:
    void update();
    void handleKeys();
    void render();
    void drawUi();

    InputState sceneInput() const;
    glm::vec2 panAxes() const;
    Ray cursorRay(const InputState& input) const;
    Material displayMaterial(std::size_t index) const;

    Window window_;
    ImGuiLayer imgui_;
    FrameTimer timer_;
    Renderer renderer_;
    Mesh floor_;
    ExhibitSet exhibits_;

    CameraController cameraController_;
    PartInteraction partInteraction_;
    Lighting lighting_;

    ui::DebugPanelSettings settings_;
    bool showUi_ = true;
    bool f1WasDown_ = false;
};
