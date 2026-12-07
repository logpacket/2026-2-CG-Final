#include "app/App.h"

#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Camera.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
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
constexpr float kExplodedGapMeters = 0.35f;
constexpr float kSameDirectionThreshold = 0.95f;

float projectedRadius(const Aabb& bounds, const glm::vec3& direction)
{
    return glm::dot(bounds.size() * 0.5f, glm::abs(direction));
}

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

    if (assemblySettings_.explodedAmount > 0.0f && !partInteraction_.isBusy() &&
        !partInteraction_.isGrabbing()) {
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
        const std::vector<Transform> transforms = explodedDisplayTransforms();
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
    room_.draw(renderer_);

    const auto displayTransforms = explodedDisplayTransforms();

    const bool engineRunning = engineAnimation_.isRunning();

    const InlineFourEngineMotion motion = engineAnimation_.inlineFourMotion();

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const SceneObject& exhibit = exhibits_[i];

        const glm::mat4 model = displayTransforms[i].matrix();

        const Material material = engineRunning ? exhibit.material : displayMaterial(i);

        if (!engineRunning) {
            drawExhibit(i, *exhibit.mesh, material, model);

            continue;
        }

        const auto& id = exhibits_.id(i);

        if (id == "crankshaft") {
            renderer_.draw(*exhibit.mesh, material, model * motion.crankshaft);

        } else if (id == "piston_assembly") {
            // 피스톤과 커넥팅 로드를 실린더별로 구동한다.
            for (const CylinderMotion& cylinder : motion.cylinders) {
                renderer_.draw(engineAnimationMeshes_.piston, material, model * cylinder.piston);

                renderer_.draw(engineAnimationMeshes_.connectingRod, material,
                               model * cylinder.connectingRod);
            }

        } else if (id == "camshaft") {
            for (const glm::mat4& transform : motion.camshafts) {
                renderer_.draw(engineAnimationMeshes_.camshaft, material, model * transform);
            }

        } else if (id == "valve") {
            // 실린더별 밸브 개폐와 스프링 압축을 표시한다.
            for (const ValveMotion& valve : motion.valves) {
                renderer_.draw(engineAnimationMeshes_.valve, material, model * valve.valve);

                renderer_.draw(engineAnimationMeshes_.valveSpring, material, model * valve.spring);
            }

        } else {
            // 점화 플러그를 포함한 고정 부품은 기존 메시를 사용한다.
            drawExhibit(i, *exhibit.mesh, material, model);
        }
    }

    if (!engineRunning) {
        renderAssemblyPreview();
    }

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

std::vector<Transform> App::explodedDisplayTransforms() const
{
    std::vector<Transform> displayTransforms;
    displayTransforms.reserve(exhibits_.size());

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        displayTransforms.push_back(exhibits_[i].transform);
    }

    const float amount = glm::clamp(assemblySettings_.explodedAmount, 0.0f, 1.0f);

    if (amount <= 0.0f || partInteraction_.isGrabbing() || partInteraction_.isBusy() ||
        engineAnimation_.isRunning()) {
        return displayTransforms;
    }

    std::map<PartId, std::size_t> indexById;
    std::vector<PartId> roots;
    roots.reserve(exhibits_.size());

    std::vector<glm::vec3> directions(exhibits_.size(), glm::vec3(0.0f));
    std::map<PartId, float> liftsByRoot;
    std::map<PartId, float> lowestByRoot;

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        indexById.emplace(exhibits_.id(i), i);
        roots.push_back(partInteraction_.assembly().rootOf(exhibits_.id(i)));

        const Aabb bounds = worldBounds(exhibits_[i]);

        if (!bounds.isEmpty()) {
            const auto lowest = lowestByRoot.try_emplace(roots.back(), bounds.min.y).first;
            lowest->second = glm::min(lowest->second, bounds.min.y);
        }
    }

    const auto& slots = partInteraction_.assembly().slots();

    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (!partInteraction_.assembly().isSlotOccupied(i)) {
            continue;
        }

        const AssemblySlot& slot = slots[i];

        const auto part = indexById.find(slot.partId);
        const auto parent = indexById.find(slot.parentId);

        if (part == indexById.end() || parent == indexById.end()) {
            continue;
        }

        const std::size_t partIndex = part->second;

        const PartId& rootId = roots[partIndex];
        const auto root = indexById.find(rootId);

        if (root == indexById.end()) {
            continue;
        }

        const glm::vec3 direction = exhibits_[parent->second].transform.rotation * slot.explodeDirection;

        const Aabb partBounds =
            exhibits_[partIndex].localBounds.transformed(displayTransforms[partIndex].matrix());

        const Aabb rootBounds =
            exhibits_[root->second].localBounds.transformed(displayTransforms[root->second].matrix());

        if (partBounds.isEmpty() || rootBounds.isEmpty()) {
            continue;
        }

        float furthest = glm::dot(rootBounds.center(), direction) + projectedRadius(rootBounds, direction);

        // 같은 방향으로 이동하는 부품의 경계 상자를 고려해 분해 간격을 정한다.
        for (std::size_t j = 0; j < exhibits_.size(); ++j) {
            if (roots[j] != rootId || glm::dot(directions[j], direction) < kSameDirectionThreshold) {
                continue;
            }

            const Aabb bounds = exhibits_[j].localBounds.transformed(displayTransforms[j].matrix());

            if (bounds.isEmpty()) {
                continue;
            }

            const float end = glm::dot(bounds.center(), direction) + projectedRadius(bounds, direction);

            furthest = glm::max(furthest, end);
        }

        const float partStart =
            glm::dot(partBounds.center(), direction) - projectedRadius(partBounds, direction);

        const float distance = glm::max(kExplodedGapMeters, furthest + kExplodedGapMeters - partStart);

        displayTransforms[partIndex].position += direction * distance;

        directions[partIndex] = direction;
        liftsByRoot.try_emplace(rootId, 0.0f);
    }

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        displayTransforms[i].position =
            glm::mix(exhibits_[i].transform.position, displayTransforms[i].position, amount);
    }

    // 기존 받침 높이보다 아래로 내려가지 않도록 조립체의 표시 높이를 보정한다.
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        auto lift = liftsByRoot.find(roots[i]);

        if (lift == liftsByRoot.end()) {
            continue;
        }

        const Aabb bounds = exhibits_[i].localBounds.transformed(displayTransforms[i].matrix());

        if (!bounds.isEmpty()) {
            const auto lowest = lowestByRoot.find(roots[i]);

            if (lowest != lowestByRoot.end()) {
                lift->second = glm::max(lift->second, lowest->second - bounds.min.y);
            }
        }
    }

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const auto lift = liftsByRoot.find(roots[i]);

        if (lift != liftsByRoot.end()) {
            displayTransforms[i].position.y += lift->second;
        }
    }

    return displayTransforms;
}

ui::AssemblyPanelInfo App::assemblyPanelInfo() const
{
    static const std::map<PartId, std::string> partNames{
        {"crankshaft", "Crankshaft + Flywheel + Timing Gear"},
        {"piston_assembly", "Piston + Connecting Rod (x4)"},
        {"oil_pan", "Oil Pan"},
        {"cylinder_head", "Cylinder Head"},
        {"valve", "Valve + Valve Spring (x16)"},
        {"camshaft", "Camshaft (x2)"},
        {"spark_plug", "Spark Plug (x4)"},
        {"intake_manifold", "Intake Manifold"},
        {"exhaust_manifold", "Exhaust Manifold"},
        {"head_cap", "Cylinder Head Cap"},
    };

    ui::AssemblyPanelInfo info;
    const auto& slots = partInteraction_.assembly().slots();

    info.totalSlots = slots.size();

    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (partInteraction_.assembly().isSlotOccupied(i)) {
            ++info.attachedSlots;
            continue;
        }

        const PartId& partId = slots[i].partId;
        const auto name = partNames.find(partId);

        info.remainingParts.push_back(name != partNames.end() ? name->second : partId);
    }

    info.engineRunning = engineAnimation_.isRunning();

    info.engineCanStart = !info.engineRunning && info.totalSlots > 0 &&
                          info.attachedSlots == info.totalSlots && !partInteraction_.isBusy() &&
                          !partInteraction_.isGrabbing() && assemblySettings_.explodedAmount <= 0.0f;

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

    engineAnimation_.setRpm(assemblySettings_.rpm);

    if (assemblySettings_.stopEngineRequested) {
        engineAnimation_.stop();

    } else if (assemblySettings_.startEngineRequested && assemblyPanelInfo().engineCanStart) {
        engineAnimation_.start();
    }

    assemblySettings_.startEngineRequested = false;
    assemblySettings_.stopEngineRequested = false;

    if (!engineAnimation_.isRunning()) {
        if (assemblySettings_.autoAssembleRequested) {
            const auto solids = room_.solidObjects();

            // 중앙 엔진 받침대의 실제 경계 상자를 사용한다.
            if (solids.size() > 1) {
                partInteraction_.startAutoAssembly(exhibits_, worldBounds(*solids[1]),
                                                   settings_.collisionEnabled);
            }
        } else if (assemblySettings_.disassembleAllRequested) {
            partInteraction_.startDisassembly(exhibits_);
        }
    }

    assemblySettings_.autoAssembleRequested = false;
    assemblySettings_.disassembleAllRequested = false;

    if (partInteraction_.isBusy() || partInteraction_.isGrabbing() || engineAnimation_.isRunning()) {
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
