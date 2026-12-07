#include "app/App.h"

#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Camera.h"
#include "exhibition/exhibits/ExplodedView.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cstddef>
#include <vector>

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
      exhibits_(exhibitSpecs(), room_),
      lighting_(
          roomLighting(room_.ceilingMeters(), room_.partsStandTopMeters(), room_.engineStandTopMeters()))
{
    settings_.vsync = window_.isVSync();
    cameraController_.setColliders(room_.cameraColliders());
    cameraController_.setCeiling(room_.ceilingMeters());
    partInteraction_.rememberInitialTransforms(exhibits_);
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
    xray_.setEnabled(assemblySettings_.xrayEnabled);
    xray_.update(timer_.deltaSeconds());

    const InputState input = sceneInput();

    moveCamera(input);

    if (engineAnimation_.isRunning()) {
        engineAnimation_.update(timer_.deltaSeconds());
        return;
    }

    if (isShowingExplodedView()) {
        return;
    }

    partInteraction_.update(input, cursorRay(input), exhibits_, settings_.collisionEnabled,
                            timer_.deltaSeconds());
}

void App::moveCamera(const InputState& input)
{
    std::vector<SceneObject> exhibitsAsShown;
    std::vector<const SceneObject*> obstacles;
    cameraController_.setCollisionEnabled(settings_.cameraCollisionEnabled);
    if (settings_.cameraCollisionEnabled) {
        const std::vector<Transform> transforms = displayTransforms();
        const std::vector<std::size_t> held = partInteraction_.heldIndices(exhibits_);
        exhibitsAsShown.reserve(exhibits_.size());
        for (std::size_t i = 0; i < exhibits_.size(); ++i) {
            if (std::find(held.begin(), held.end(), i) != held.end()) {
                continue;
            }
            exhibitsAsShown.push_back(exhibits_[i]);
            exhibitsAsShown.back().transform = transforms[i];
        }
        for (const SceneObject& exhibit : exhibitsAsShown) {
            obstacles.push_back(&exhibit);
        }
    }
    cameraController_.update(input, moveAxes(), climbAxis(), isRunning(), timer_.deltaSeconds(), obstacles);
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
    const bool xDown = window_.isKeyDown(GLFW_KEY_X);
    if (xDown && !xWasDown_) {
        assemblySettings_.xrayEnabled = !assemblySettings_.xrayEnabled;
    }
    xWasDown_ = xDown;
}
void App::render()
{
    renderer_.beginFrame(cameraController_.camera(), lighting_, window_.framebufferSize(),
                         settings_.clearColor);
    for (const SceneObject* object : room_.objects()) {
        renderer_.draw(*object->mesh, object->material, object->transform.matrix());
    }
    drawExhibits();
    if (!engineAnimation_.isRunning()) {
        renderAssemblyPreview();
    }
    renderer_.endFrame();

    VE_GL_CHECK();
}

void App::drawExhibits()
{
    const std::vector<Transform> transforms = displayTransforms();
    const bool engineRunning = engineAnimation_.isRunning();
    const InlineFourEngineMotion motion = engineAnimation_.inlineFourMotion();

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const SceneObject& exhibit = exhibits_[i];
        const glm::mat4 model = transforms[i].matrix();
        if (!engineRunning) {
            drawExhibit(i, *exhibit.mesh, displayMaterial(i), model);
            continue;
        }
        for (const MeshPiece& piece :
             engineAnimationMeshes_.piecesOf(exhibits_.id(i), *exhibit.mesh, motion)) {
            drawExhibit(i, *piece.mesh, exhibit.material, model * piece.local);
        }
    }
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

std::vector<Transform> App::displayTransforms() const
{
    const float amount = exhibitsAtRest() ? assemblySettings_.explodedAmount : 0.0f;
    return explodedTransforms(exhibits_.objects(), exhibits_.ids(), partInteraction_.assembly(), amount);
}

bool App::exhibitsAtRest() const
{
    return !partInteraction_.isBusy() && !partInteraction_.isGrabbing() && !engineAnimation_.isRunning();
}

bool App::isShowingExplodedView() const
{
    return exhibitsAtRest() && assemblySettings_.explodedAmount > 0.0f;
}

bool App::canStartEngine() const
{
    return partInteraction_.assembly().isComplete() && exhibitsAtRest() && !isShowingExplodedView();
}

ui::AssemblyPanelInfo App::assemblyPanelInfo() const
{
    const Assembly& assembly = partInteraction_.assembly();
    ui::AssemblyPanelInfo info;
    info.totalSlots = assembly.slots().size();
    info.attachedSlots = assembly.attachedCount();
    for (const PartId& partId : assembly.unattachedParts()) {
        info.remainingParts.push_back(exhibitDisplayName(partId));
    }
    info.engineRunning = engineAnimation_.isRunning();
    info.engineCanStart = canStartEngine();
    return info;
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

    ui::drawAssemblyPanel(assemblyPanelInfo(), assemblySettings_);
    applyAssemblyRequests();
}

void App::applyAssemblyRequests()
{
    engineAnimation_.setRpm(assemblySettings_.rpm);

    if (assemblySettings_.stopEngineRequested) {
        engineAnimation_.stop();
    } else if (assemblySettings_.startEngineRequested && canStartEngine()) {
        engineAnimation_.start();
    }
    assemblySettings_.startEngineRequested = false;
    assemblySettings_.stopEngineRequested = false;

    if (!engineAnimation_.isRunning()) {
        if (assemblySettings_.autoAssembleRequested) {
            partInteraction_.startAutoAssembly(exhibits_, room_.engineStandBounds(),
                                               settings_.collisionEnabled);
        } else if (assemblySettings_.disassembleAllRequested) {
            partInteraction_.startDisassembly(exhibits_);
        }
    }
    assemblySettings_.autoAssembleRequested = false;
    assemblySettings_.disassembleAllRequested = false;

    if (!exhibitsAtRest()) {
        assemblySettings_.explodedAmount = 0.0f;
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

float App::climbAxis() const
{
    if (imgui_.wantsKeyboard()) {
        return 0.0f;
    }
    return keyAxis(window_, GLFW_KEY_Q, GLFW_KEY_Z);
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

void App::drawExhibit(std::size_t index, const Mesh& mesh, const Material& material, const glm::mat4& model)
{
    if (xray_.amount() > 0.0f && isEngineShell(exhibits_.id(index))) {
        renderer_.drawXray(mesh, material, model, xray_.amount());
    } else {
        renderer_.draw(mesh, material, model);
    }
}
