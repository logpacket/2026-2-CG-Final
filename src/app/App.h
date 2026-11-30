// 프로그램 본체: 창, ImGui, 렌더러와 전시 부품을 갖고 메인 루프를 돌린다.
#pragma once

#include "core/FrameTimer.h"
#include "core/InputState.h"
#include "core/math/Ray.h"
#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/interaction/PartDragger.h"
#include "engine/platform/ImGuiLayer.h"
#include "engine/platform/Window.h"
#include "engine/render/Light.h"
#include "engine/render/Renderer.h"
#include "engine/scene/Camera.h"
#include "engine/scene/OrbitCamera.h"
#include "exhibition/exhibits/Exhibits.h"
#include "exhibition/ui/DebugPanel.h"

#include <cstddef>
#include <optional>
#include <vector>

// 확장: 새 상호작용(회전, 조립)은 멤버로 추가하고 update() 에서 호출한다.
// 주의: 멤버는 선언의 역순으로 소멸한다. GL 리소스를 가진 멤버는 반드시 window_ 보다 아래에 선언해야
//       GL 컨텍스트가 살아 있을 때 정리된다.
class App {
public:
    App();
    void run();

private:
    void update();
    void handleKeys();
    void updateCamera(const InputState& input);
    void updateDrag(const InputState& input);
    void grabUnderCursor(const InputState& input);
    void render();
    void drawUi();

    Ray cursorRay(const InputState& input) const;
    float aspectRatio() const;

    Window window_;
    ImGuiLayer imgui_;
    FrameTimer timer_;
    Renderer renderer_;
    Mesh floor_;
    std::vector<Exhibit> exhibits_;

    Camera camera_;
    OrbitCamera orbitCamera_{glm::vec3(0.0f, 1.0f, 0.0f), 0.0f, 0.38f, 16.0f};
    bool orbiting_ = false;  // 3D 화면에서 시작한 오른쪽 드래그 중이다
    PartDragger dragger_;
    std::optional<std::size_t> selected_;
    bool moveBlocked_ = false;  // 이번 드래그가 다른 부품에 막혀 있다

    Lighting lighting_;
    Material floorMaterial_{{0.20f, 0.21f, 0.23f}, 0.0f, 0.9f};

    ui::DebugPanelSettings settings_;
    bool showUi_ = true;
    bool f1WasDown_ = false;
};
