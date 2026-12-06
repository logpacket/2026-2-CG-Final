#include "app/App.h"

#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Camera.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr const char* kWindowTitle = "Interactive 3D Virtual Exhibition";

// 1인칭 처음 시점: 앞쪽(+Z) 부품 받침대 뒤, 전시관 벽 안쪽에서 가운데 엔진 받침대 쪽을 본다.
// 받침대 윗면이 바닥에서 약 5.5 m 라서, 눈높이를 그보다 높여 받침대 위 부품이 보이게 한다.
constexpr glm::vec3 kInitialEyePosition{0.0f, 7.5f, 58.0f};
constexpr float kInitialEyeYawRadians = 0.0f;       // -Z 쪽(전시관 가운데)을 본다
constexpr float kInitialEyePitchRadians = -0.12f;   // 살짝 내려다본다
constexpr float kLookRadiansPerPixel = 0.003f;
constexpr float kWalkMetersPerSecond = 4.0f;
constexpr float kRunMultiplier = 3.0f;              // Shift 를 누르면 이만큼 빨라진다

constexpr glm::vec3 kHighlightColor{1.0f, 0.85f, 0.4f};
constexpr float kHighlightAmount = 0.45f;

float keyAxis(const Window& window, int positiveKey, int negativeKey)
{
    return (window.isKeyDown(positiveKey) ? 1.0f : 0.0f) - (window.isKeyDown(negativeKey) ? 1.0f : 0.0f);
}

Material highlighted(Material material)
{
    material.baseColor = glm::mix(material.baseColor, kHighlightColor, kHighlightAmount);
    return material;
}

}  // namespace

App::App()
    : window_(kWindowWidth, kWindowHeight, kWindowTitle), imgui_(window_.handle()),
      exhibits_(loadExhibits(exhibitSpecs(), room_.partsStandTopMeters())),
      firstPersonCamera_(kInitialEyePosition, kInitialEyeYawRadians, kInitialEyePitchRadians),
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
    const InputState& input = window_.input();
    updateCamera(input);
    updateDrag(input);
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

void App::updateCamera(const InputState& input)
{
    if (!imgui_.wantsKeyboard()) {
        const bool running = window_.isKeyDown(GLFW_KEY_LEFT_SHIFT) || window_.isKeyDown(GLFW_KEY_RIGHT_SHIFT);
        const float meters = kWalkMetersPerSecond * (running ? kRunMultiplier : 1.0f) * timer_.deltaSeconds();
        const glm::vec2 moveAxes(keyAxis(window_, GLFW_KEY_D, GLFW_KEY_A), keyAxis(window_, GLFW_KEY_W, GLFW_KEY_S));
        firstPersonCamera_.move(moveAxes, meters);
    }
    // 오른쪽 버튼을 누른 채 커서를 움직이면 고개를 돌린다 (오른쪽으로 밀면 오른쪽, 위로 밀면 위를 본다)
    if (input.rightButton.pressed && !imgui_.wantsMouse()) {
        turning_ = true;
    }
    if (!input.rightButton.down) {
        turning_ = false;
    }
    if (turning_) {
        firstPersonCamera_.look(-input.cursorDeltaWindow.x * kLookRadiansPerPixel,
                                -input.cursorDeltaWindow.y * kLookRadiansPerPixel);
    }
}

void App::updateDrag(const InputState& input)
{
    if (input.leftButton.pressed && !imgui_.wantsMouse()) {
        grabUnderCursor(input);
    }
    if (input.leftButton.released) {
        dragger_.release();
    }
    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return;
    }
    const std::optional<glm::vec3> target = dragger_.dragTo(cursorRay(input));
    if (target.has_value()) {
        exhibits_.objects[*selected_].transform.position = clampToRoomFloor(*target);
    }
}

void App::grabUnderCursor(const InputState& input)
{
    const Ray ray = cursorRay(input);
    const std::optional<ExhibitHit> hit = pickExhibit(exhibits_.objects, ray);
    if (!hit.has_value()) {
        selected_.reset();
        dragger_.release();
        return;
    }
    selected_ = hit->index;
    dragger_.grab(ray.at(hit->distance), exhibits_.objects[hit->index].transform.position);
}

void App::render()
{
    renderer_.beginFrame(firstPersonCamera_.camera(), lighting_, window_.framebufferSize(), settings_.clearColor);
    room_.draw(renderer_);
    for (std::size_t i = 0; i < exhibits_.objects.size(); ++i) {
        const SceneObject& exhibit = exhibits_.objects[i];
        const Material material = selected_ == i ? highlighted(exhibit.material) : exhibit.material;
        renderer_.draw(*exhibit.mesh, material, exhibit.transform.matrix());
    }
    renderer_.endFrame();
    VE_GL_CHECK();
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

Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection = firstPersonCamera_.camera().viewProjection(aspectRatio(window_.framebufferSize()));
    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));
    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}
