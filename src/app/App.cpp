#include "app/App.h"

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

constexpr glm::vec3 kSelectedColor{1.0f, 0.85f, 0.4f};
constexpr glm::vec3 kBlockedColor{1.0f, 0.3f, 0.25f};
constexpr float kHighlightAmount = 0.45f;

constexpr glm::vec3 kAssemblyPreviewColor{0.3f, 0.8f, 1.0f};
constexpr float kAssemblyPreviewOpacity = 0.35f;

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
      exhibits_(exhibitSpecs(), room_.partsStandTopMeters(), room_.solidObjects()),
      lighting_(room_.lighting())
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

void App::update()
{
    handleKeys();
    const InputState input = sceneInput();
    cameraController_.update(input, moveAxes(), isRunning(), timer_.deltaSeconds());
    partInteraction_.update(input, cursorRay(input), exhibits_, settings_.collisionEnabled,
                            timer_.deltaSeconds());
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
    renderer_.beginFrame(cameraController_.camera(), lighting_, window_.framebufferSize(),
                         settings_.clearColor);
    room_.draw(renderer_);
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const SceneObject& exhibit = exhibits_[i];
        renderer_.draw(*exhibit.mesh, displayMaterial(i), exhibit.transform.matrix());
    }

    renderAssemblyPreview();

    renderer_.endFrame();
    VE_GL_CHECK();
}

void App::renderAssemblyPreview()
{
    const auto selected = partInteraction_.selected();

    if (!selected.has_value()) {
        return;
    }

    const auto preview = partInteraction_.previewTransform(exhibits_);

    if (!preview.has_value()) {
        return;
    }

    const SceneObject& exhibit = exhibits_[*selected];

    Material material = exhibit.material;
    material.baseColor = kAssemblyPreviewColor;
    material.metallic = 0.0f;
    material.roughness = 0.6f;

    renderer_.drawTransparent(*exhibit.mesh, material, preview->matrix(), kAssemblyPreviewOpacity);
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
InputState App::sceneInput() const
{
    const InputState& input = window_.input();
    return imgui_.wantsMouse() ? withoutNewMouseInput(input) : input;
}

glm::vec2 App::moveAxes() const
{
    if (imgui_.wantsKeyboard()) {
        return glm::vec2(0.0f);
    }
    return {keyAxis(window_, GLFW_KEY_D, GLFW_KEY_A), keyAxis(window_, GLFW_KEY_W, GLFW_KEY_S)};
}

bool App::isRunning() const
{
    return window_.isKeyDown(GLFW_KEY_LEFT_SHIFT) || window_.isKeyDown(GLFW_KEY_RIGHT_SHIFT);
}
Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection =
        cameraController_.camera().viewProjection(aspectRatio(window_.framebufferSize()));
    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));
    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}
Material App::displayMaterial(std::size_t index) const
{
    const Material& material = exhibits_[index].material;
    if (partInteraction_.selected() != index) {
        return material;
    }
    return highlighted(material, partInteraction_.isBlocked() ? kBlockedColor : kSelectedColor);
}