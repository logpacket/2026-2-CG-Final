#include "app/App.h"

#include "core/geometry/Primitives.h"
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
constexpr float kFloorSizeMeters = 24.0f;
// 짙은 회색의 거친 비금속 바닥
constexpr Material kFloorMaterial{/*baseColor=*/{0.20f, 0.21f, 0.23f}, /*metallic=*/0.0f, /*roughness=*/0.9f};

constexpr float kOrbitRadiansPerPixel = 0.005f;
constexpr float kPanSpeedPerDistance = 0.5f;  // 1초에 카메라 거리의 절반만큼 움직인다. 멀리서 볼수록 빠르다

constexpr glm::vec3 kSelectedColor{1.0f, 0.85f, 0.4f};
constexpr glm::vec3 kBlockedColor{1.0f, 0.3f, 0.25f};  // 끌고 있는 부품이 다른 부품에 부딪혔다
constexpr float kHighlightAmount = 0.45f;

// positiveKey 만 누르면 1, negativeKey 만 누르면 -1, 둘 다 누르거나 안 누르면 0
float keyAxis(const Window& window, int positiveKey, int negativeKey)
{
    return (window.isKeyDown(positiveKey) ? 1.0f : 0.0f) - (window.isKeyDown(negativeKey) ? 1.0f : 0.0f);
}

// 부품 위치가 바닥 밖으로 나가지 않게 한다.
glm::vec3 clampToFloor(const glm::vec3& position)
{
    constexpr float kHalfSize = kFloorSizeMeters * 0.5f;
    return {glm::clamp(position.x, -kHalfSize, kHalfSize), position.y,
            glm::clamp(position.z, -kHalfSize, kHalfSize)};
}

Material highlighted(Material material, const glm::vec3& color)
{
    material.baseColor = glm::mix(material.baseColor, color, kHighlightAmount);
    return material;
}

}  // namespace

App::App()
    : window_(kWindowWidth, kWindowHeight, kWindowTitle), imgui_(window_.handle()),
      floor_(makePlane(kFloorSizeMeters)), exhibits_(loadExhibits(exhibitSpecs()))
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
        const float panMeters = kPanSpeedPerDistance * orbitCamera_.distanceMeters() * timer_.deltaSeconds();
        // WASD: x = D - A (화면 오른쪽), y = W - S (화면 안쪽)
        const glm::vec2 panAxes(keyAxis(window_, GLFW_KEY_D, GLFW_KEY_A),
                                keyAxis(window_, GLFW_KEY_W, GLFW_KEY_S));
        orbitCamera_.pan(panAxes, panMeters);
    }
    // 드래그는 시작한 곳으로 판단한다. 3D 화면에서 시작했으면 커서가 ImGui 창 위로 지나가도 이어진다.
    if (input.rightButton.pressed && !imgui_.wantsMouse()) {
        orbiting_ = true;
    }
    if (!input.rightButton.down) {
        orbiting_ = false;
    }
    if (orbiting_) {
        orbitCamera_.orbit(-input.cursorDeltaWindow.x * kOrbitRadiansPerPixel,
                           input.cursorDeltaWindow.y * kOrbitRadiansPerPixel);
    }
    if (!imgui_.wantsMouse()) {
        orbitCamera_.zoom(input.scrollSteps);
    }
}

void App::updateDrag(const InputState& input)
{
    if (input.leftButton.pressed && !imgui_.wantsMouse()) {
        grabUnderCursor(input);
    }
    if (input.leftButton.released) {
        dragger_.release();
        moveBlocked_ = false;
    }
    // 집은 부품은 늘 선택된 부품이다 (grabUnderCursor).
    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return;
    }
    const std::optional<glm::vec3> target = dragger_.dragTo(cursorRay(input));
    if (!target.has_value()) {
        return;
    }
    const glm::vec3 onFloor = clampToFloor(*target);
    if (settings_.collisionEnabled) {
        moveBlocked_ = moveExhibit(exhibits_, *selected_, onFloor).outcome != MoveOutcome::Reached;
    } else {
        exhibits_[*selected_].transform.position = onFloor;
        moveBlocked_ = false;
    }
}

void App::grabUnderCursor(const InputState& input)
{
    const Ray ray = cursorRay(input);
    const std::optional<ExhibitHit> hit = pickExhibit(exhibits_, ray);
    if (!hit.has_value()) {
        selected_.reset();
        dragger_.release();
        return;
    }
    selected_ = hit->index;
    dragger_.grab(ray.at(hit->distance), exhibits_[hit->index].transform.position);
}

void App::render()
{
    // 창 크기가 바뀌어도 매 프레임 현재 크기로 뷰포트와 화면 비율을 맞춘다.
    renderer_.beginFrame(orbitCamera_.camera(), lighting_, window_.framebufferSize(), settings_.clearColor);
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

// 선택된 부품은 밝게, 다른 부품에 부딪힌 채 끌고 있으면 빨갛게 보인다.
Material App::displayMaterial(std::size_t index) const
{
    const Material& material = exhibits_[index].material;
    if (selected_ != index) {
        return material;
    }
    return highlighted(material, moveBlocked_ ? kBlockedColor : kSelectedColor);
}

Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection =
        orbitCamera_.camera().viewProjection(aspectRatio(window_.framebufferSize()));
    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));
    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}
