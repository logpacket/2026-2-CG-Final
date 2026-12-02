#include "app/App.h"

#include "core/geometry/Primitives.h"
#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Camera.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>
#include <glm/vec3.hpp>

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr const char* kWindowTitle = "Interactive 3D Virtual Exhibition";
constexpr float kFloorSizeMeters = 24.0f;
// 짙은 회색의 거친 비금속 바닥
constexpr Material kFloorMaterial{/*baseColor=*/{0.20f, 0.21f, 0.23f}, /*metallic=*/0.0f, /*roughness=*/0.9f};

constexpr glm::vec3 kSelectedColor{1.0f, 0.85f, 0.4f};
constexpr glm::vec3 kBlockedColor{1.0f, 0.3f, 0.25f};  // 끌고 있는 부품이 다른 부품에 부딪혔다
constexpr float kHighlightAmount = 0.45f;

// positiveKey 만 누르면 1, negativeKey 만 누르면 -1, 둘 다 누르거나 안 누르면 0
float keyAxis(const Window& window, int positiveKey, int negativeKey)
{
    return (window.isKeyDown(positiveKey) ? 1.0f : 0.0f) - (window.isKeyDown(negativeKey) ? 1.0f : 0.0f);
}

Material highlighted(Material material, const glm::vec3& color)
{
    material.baseColor = glm::mix(material.baseColor, color, kHighlightAmount);
    return material;
}

}  // namespace

App::App()
    : window_(kWindowWidth, kWindowHeight, kWindowTitle), imgui_(window_.handle()),
      floor_(makePlane(kFloorSizeMeters)), exhibits_(exhibitSpecs()),
      partInteraction_(kFloorSizeMeters * 0.5f)
{
    settings_.vsync = window_.isVSync();
}

void App::run()
{
    while (!window_.shouldClose()) {
        window_.pollEvents();
        if (window_.isMinimized()) {
            window_.waitEvents();  // 최소화 중에는 CPU 를 쓰지 않고 기다린다
            continue;
        }

        timer_.tick(glfwGetTime());
        imgui_.beginFrame();

        update();
        render();
        drawUi();

        imgui_.endFrame();
        window_.swapBuffers();
    }
}

// 시점을 먼저 움직이고, 움직인 시점에서 커서 광선을 만들어 부품 조작에 쓴다.
void App::update()
{
    handleKeys();
    const InputState input = sceneInput();
    cameraController_.update(input, panAxes(), timer_.deltaSeconds());
    partInteraction_.update(input, cursorRay(input), exhibits_, settings_.collisionEnabled);
}

void App::handleKeys()
{
    if (imgui_.wantsKeyboard()) {
        return;
    }
    if (window_.isKeyDown(GLFW_KEY_ESCAPE)) {
        window_.requestClose();
    }
    const bool f1Down = window_.isKeyDown(GLFW_KEY_F1);
    if (f1Down && !f1WasDown_) {
        showUi_ = !showUi_;
    }
    f1WasDown_ = f1Down;
}

void App::render()
{
    // 창 크기가 바뀌어도 매 프레임 현재 크기로 뷰포트와 화면 비율을 맞춘다.
    renderer_.beginFrame(cameraController_.camera(), lighting_, window_.framebufferSize(),
                         settings_.clearColor);
    renderer_.draw(floor_, kFloorMaterial, glm::mat4(1.0f));
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const Exhibit& exhibit = exhibits_[i];
        renderer_.draw(exhibit.mesh, displayMaterial(i), exhibit.transform.matrix());
    }
    renderer_.endFrame();
    VE_GL_CHECK();  // 어디서 났는지 모르는 GL 오류를 매 프레임 한 번 잡는다
}

void App::drawUi()
{
    if (!showUi_) {
        return;
    }
    ui::DebugPanelInfo info;
    info.fps = timer_.fps();
    info.frameMs = timer_.frameMilliseconds();
    info.framebufferSize = window_.framebufferSize();
    ui::drawDebugPanel(info, settings_);

    if (settings_.vsync != window_.isVSync()) {
        window_.setVSync(settings_.vsync);
    }
}

// ImGui 창 위에서 시작한 클릭과 휠은 3D 장면으로 넘기지 않는다.
InputState App::sceneInput() const
{
    const InputState& input = window_.input();
    return imgui_.wantsMouse() ? withoutNewMouseInput(input) : input;
}

// WASD: x = D - A (화면 오른쪽), y = W - S (화면 안쪽). ImGui 가 키보드를 쓰는 동안은 움직이지 않는다.
glm::vec2 App::panAxes() const
{
    if (imgui_.wantsKeyboard()) {
        return glm::vec2(0.0f);
    }
    return {keyAxis(window_, GLFW_KEY_D, GLFW_KEY_A), keyAxis(window_, GLFW_KEY_W, GLFW_KEY_S)};
}

Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection =
        cameraController_.camera().viewProjection(aspectRatio(window_.framebufferSize()));
    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));
    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}

// 선택된 부품은 밝게, 다른 부품에 부딪힌 채 끌고 있으면 빨갛게 보인다.
Material App::displayMaterial(std::size_t index) const
{
    const Material& material = exhibits_[index].material;
    if (partInteraction_.selected() != index) {
        return material;
    }
    return highlighted(material, partInteraction_.isBlocked() ? kBlockedColor : kSelectedColor);
}
