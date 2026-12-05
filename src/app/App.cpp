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

Material floorMaterial()
{
    Material material;
    material.baseColor = glm::vec3(0.20f, 0.21f, 0.23f);
    material.metallic = 0.0f;
    material.roughness = 0.9f;
    return material;
}

constexpr float kOrbitRadiansPerPixel = 0.005f;
constexpr float kPanSpeedPerDistance = 0.5f;

constexpr glm::vec3 kHighlightColor{1.0f, 0.85f, 0.4f};
constexpr float kHighlightAmount = 0.45f;

float keyAxis(const Window& window, int positiveKey, int negativeKey)
{
    return (window.isKeyDown(positiveKey) ? 1.0f : 0.0f) - (window.isKeyDown(negativeKey) ? 1.0f : 0.0f);
}

glm::vec3 clampToFloor(const glm::vec3& position)
{
    constexpr float kHalfSize = kFloorSizeMeters * 0.5f;
    return {glm::clamp(position.x, -kHalfSize, kHalfSize), position.y,
            glm::clamp(position.z, -kHalfSize, kHalfSize)};
}

Material highlighted(Material material)
{
    material.baseColor = glm::mix(material.baseColor, kHighlightColor, kHighlightAmount);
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
        const glm::vec2 panAxes(keyAxis(window_, GLFW_KEY_D, GLFW_KEY_A),
                                keyAxis(window_, GLFW_KEY_W, GLFW_KEY_S));
        orbitCamera_.pan(panAxes, panMeters);
    }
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
    }
    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return;
    }
    const std::optional<glm::vec3> target = dragger_.dragTo(cursorRay(input));
    if (target.has_value()) {
        exhibits_[*selected_].transform.position = clampToFloor(*target);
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
    renderer_.beginFrame(orbitCamera_.camera(), lighting_, window_.framebufferSize(), settings_.clearColor);
    renderer_.draw(floor_, floorMaterial(), glm::mat4(1.0f));
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const Exhibit& exhibit = exhibits_[i];
        const Material material = selected_ == i ? highlighted(exhibit.material) : exhibit.material;
        renderer_.draw(exhibit.mesh, material, exhibit.transform.matrix());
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

    // 조립 패널에 전달할 임시 조립 정보
    // Issue #17 구현 이후 실제 조립 슬롯 데이터로 교체한다.
    ui::AssemblyPanelInfo assemblyInfo;

    // 전체 조립 슬롯 개수와 현재 조립된 슬롯 개수
    assemblyInfo.totalSlots = 4;
    assemblyInfo.attachedSlots =
        assemblyPreviewAttached_ ? assemblyInfo.totalSlots : 0;

    // 아직 조립되지 않은 부품 목록을 구성한다.
    if (!assemblyPreviewAttached_) {
        assemblyInfo.remainingParts = {
            "Crankshaft",
            "Gear",
            "Piston Assembly",
            "Spark Plug"
        };
    }

    // 조립 정보와 설정값을 전달하여 조립 패널을 그린다.
    ui::drawAssemblyPanel(assemblyInfo, assemblySettings_);

    // 자동 조립 버튼을 눌렀을 때 임시 조립 상태를 변경한다.
    if (assemblySettings_.autoAssembleRequested) {
        assemblyPreviewAttached_ = true;
        assemblySettings_.explodedAmount = 0.0f;

        // 동일한 요청이 다음 프레임에서 반복되지 않도록 초기화한다.
        assemblySettings_.autoAssembleRequested = false;
    }

    // 전체 분해 버튼을 눌렀을 때 임시 조립 상태를 초기화한다.
    if (assemblySettings_.disassembleAllRequested) {
        assemblyPreviewAttached_ = false;
        assemblySettings_.explodedAmount = 0.0f;
        assemblySettings_.disassembleAllRequested = false;
    }
}

Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection =
        orbitCamera_.camera().viewProjection(aspectRatio(window_.framebufferSize()));
    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));
    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}
