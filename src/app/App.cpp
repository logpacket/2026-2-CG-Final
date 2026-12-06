#include "app/App.h"

#include "core/geometry/Primitives.h"
#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Camera.h"
#include "exhibition/exhibits/AssemblySlots.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

#include <map>
#include <optional>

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

void placeAssemblyOnFloor(std::vector<Exhibit>& exhibits, const Assembly& assembly, const PartId& partId)
{
    const PartId root = assembly.rootOf(partId);
    std::optional<float> lowestY;

    for (const Exhibit& exhibit : exhibits) {
        if (assembly.rootOf(exhibit.id) != root) {
            continue;
        }

        const Aabb bounds = exhibit.localBounds.transformed(exhibit.transform.matrix());

        if (!bounds.isEmpty() && (!lowestY.has_value() || bounds.min.y < *lowestY)) {
            lowestY = bounds.min.y;
        }
    }

    if (!lowestY.has_value()) {
        return;
    }

    for (Exhibit& exhibit : exhibits) {
        if (assembly.rootOf(exhibit.id) == root) {
            exhibit.transform.position.y -= *lowestY;
        }
    }
}

}  // namespace

App::App()
    : window_(kWindowWidth, kWindowHeight, kWindowTitle), imgui_(window_.handle()),
      floor_(makePlane(kFloorSizeMeters)), exhibits_(loadExhibits(exhibitSpecs()))
{
    settings_.vsync = window_.isVSync();
    assembly_.setSlots(assemblySlots());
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

    if (!dragger_.isGrabbing() || !selected_.has_value()) {
        return;
    }

    const Ray ray = cursorRay(input);
    const std::optional<glm::vec3> target = dragger_.dragTo(ray);

    Exhibit& exhibit = exhibits_[*selected_];

    if (target.has_value()) {
        exhibit.transform.position = clampToFloor(*target);
        updateAssemblyTransforms();
        candidateSlot_ = findAssemblyCandidate(ray);
    } else {
        candidateSlot_.reset();
    }

    if (input.leftButton.released) {
        if (candidateSlot_.has_value() && assembly_.attach(exhibit.id, *candidateSlot_)) {
            updateAssemblyTransforms();
        }

        placeAssemblyOnFloor(exhibits_, assembly_, exhibit.id);

        dragger_.release();
        candidateSlot_.reset();
    }
}

void App::grabUnderCursor(const InputState& input)
{
    candidateSlot_.reset();

    const Ray ray = cursorRay(input);
    const std::optional<ExhibitHit> hit = pickExhibit(exhibits_, ray);
    if (!hit.has_value()) {
        selected_.reset();
        dragger_.release();
        return;
    }

    selected_ = hit->index;

    const Exhibit& exhibit = exhibits_[hit->index];

    if (assembly_.isAttached(exhibit.id)) {
        const PartId previousRoot = assembly_.rootOf(exhibit.id);

        if (assembly_.detach(exhibit.id)) {
            placeAssemblyOnFloor(exhibits_, assembly_, previousRoot);
        }
    }

    dragger_.grab(ray.at(hit->distance), exhibit.transform.position);
}

void App::updateAssemblyTransforms()
{
    std::map<PartId, Transform> transforms;

    for (const Exhibit& exhibit : exhibits_) {
        transforms.emplace(exhibit.id, exhibit.transform);
    }

    for (Exhibit& exhibit : exhibits_) {
        if (!assembly_.isAttached(exhibit.id)) {
            continue;
        }

        const auto transform = assembly_.worldTransform(exhibit.id, transforms);

        if (transform.has_value()) {
            exhibit.transform = *transform;
        }
    }
}

std::optional<std::size_t> App::findAssemblyCandidate(const Ray& ray) const
{
    if (!selected_.has_value()) {
        return std::nullopt;
    }

    const auto distance = intersectHorizontalPlane(ray, 0.0f);

    if (!distance.has_value()) {
        return std::nullopt;
    }

    const glm::vec3 cursor = ray.at(*distance);
    const glm::vec2 cursorXZ(cursor.x, cursor.z);

    std::map<PartId, Transform> transforms;
    std::map<PartId, Aabb> localBounds;

    for (const Exhibit& exhibit : exhibits_) {
        transforms.emplace(exhibit.id, exhibit.transform);
        localBounds.emplace(exhibit.id, exhibit.localBounds);
    }

    return assembly_.findCandidateSlot(exhibits_[*selected_].id, cursorXZ, transforms, localBounds);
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
}

Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection =
        orbitCamera_.camera().viewProjection(aspectRatio(window_.framebufferSize()));

    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));

    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}