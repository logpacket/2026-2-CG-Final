#include "app/App.h"

#include "core/geometry/Primitives.h"
#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Material.h"
#include "engine/scene/Camera.h"
#include "exhibition/exhibits/AssemblySlots.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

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

constexpr float kAssemblyDurationSeconds = 0.3f;

constexpr glm::vec3 kAssemblyPreviewColor{0.3f, 0.8f, 1.0f};
constexpr float kAssemblyPreviewOpacity = 0.35f;

constexpr float kExplodedGapMeters = 0.35f;
constexpr float kSameDirectionThreshold = 0.999f;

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

float projectedRadius(const Aabb& bounds, const glm::vec3& direction)
{
    return glm::dot(bounds.size() * 0.5f, glm::abs(direction));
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

    initialExhibitTransforms_.reserve(exhibits_.size());

    for (const Exhibit& exhibit : exhibits_) {
        initialExhibitTransforms_.push_back(exhibit.transform);
    }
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

    if (!assemblyAnimations_.empty()) {
        updateAssemblyAnimation();
    } else if (autoAssembling_) {
        updateAutoAssembly();
    } else if (assemblySettings_.explodedAmount <= 0.0f || dragger_.isGrabbing()) {
        updateDrag(input);
    }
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

    const std::size_t exhibitIndex = *selected_;

    const Ray ray = cursorRay(input);
    const std::optional<glm::vec3> target = dragger_.dragTo(ray);

    Exhibit& exhibit = exhibits_[exhibitIndex];

    if (target.has_value()) {
        exhibit.transform.position = clampToFloor(*target);
        updateAssemblyTransforms();
        candidateSlot_ = findAssemblyCandidate(ray);
    } else {
        candidateSlot_.reset();
    }

    if (input.leftButton.released) {
        if (!candidateSlot_.has_value() || !startAssemblyAnimation(exhibitIndex, *candidateSlot_)) {
            placeAssemblyOnFloor(exhibits_, assembly_, exhibit.id);
        }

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

bool App::startAssemblyAnimation(std::size_t exhibitIndex, std::size_t slotIndex)
{
    const PartId& partId = exhibits_[exhibitIndex].id;

    std::vector<Transform> startTransforms;
    startTransforms.reserve(exhibits_.size());

    for (const Exhibit& exhibit : exhibits_) {
        startTransforms.push_back(exhibit.transform);
    }

    if (!assembly_.attach(partId, slotIndex)) {
        return false;
    }

    updateAssemblyTransforms();
    placeAssemblyOnFloor(exhibits_, assembly_, partId);

    const PartId root = assembly_.rootOf(partId);

    assemblyAnimations_.clear();
    assemblyElapsedSeconds_ = 0.0f;

    // 바닥 높이 보정으로 이동하는 부모와 자식 부품도 함께 보간한다.
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        Exhibit& exhibit = exhibits_[i];

        if (assembly_.rootOf(exhibit.id) != root) {
            continue;
        }

        assemblyAnimations_.push_back(AssemblyAnimation{i, startTransforms[i], exhibit.transform});

        exhibit.transform = startTransforms[i];
    }

    return true;
}

void App::updateAssemblyAnimation()
{
    assemblyElapsedSeconds_ += timer_.deltaSeconds();

    const float progress = glm::clamp(assemblyElapsedSeconds_ / kAssemblyDurationSeconds, 0.0f, 1.0f);

    const float t = glm::smoothstep(0.0f, 1.0f, progress);

    for (const AssemblyAnimation& animation : assemblyAnimations_) {
        Transform& transform = exhibits_[animation.exhibitIndex].transform;

        if (progress >= 1.0f) {
            transform = animation.target;
            continue;
        }

        transform.position = glm::mix(animation.start.position, animation.target.position, t);

        transform.rotation = glm::slerp(animation.start.rotation, animation.target.rotation, t);

        transform.scale = glm::mix(animation.start.scale, animation.target.scale, t);
    }

    if (progress >= 1.0f) {
        assemblyAnimations_.clear();
        assemblyElapsedSeconds_ = 0.0f;
    }
}

void App::startAutoAssembly()
{
    if (autoAssembling_ || dragger_.isGrabbing() || !assemblyAnimations_.empty()) {
        return;
    }

    assemblySettings_.explodedAmount = 0.0f;
    selected_.reset();
    candidateSlot_.reset();

    autoAssembling_ = true;
}

void App::updateAutoAssembly()
{
    const auto& slots = assembly_.slots();

    // 슬롯에 정의된 순서대로 조립하고, 이미 점유된 슬롯은 건너뛴다.
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (assembly_.isSlotOccupied(i)) {
            continue;
        }

        for (std::size_t j = 0; j < exhibits_.size(); ++j) {
            if (exhibits_[j].id != slots[i].partId) {
                continue;
            }

            if (startAssemblyAnimation(j, i)) {
                return;
            }

            break;
        }

        autoAssembling_ = false;
        return;
    }

    autoAssembling_ = false;
}

void App::startDisassembly()
{
    if (autoAssembling_ || dragger_.isGrabbing() || !assemblyAnimations_.empty()) {
        return;
    }

    // 분해도 표시 중에도 화면에 보이는 위치에서 애니메이션을 시작한다.
    const auto startTransforms = explodedDisplayTransforms();
    const auto slots = assembly_.slots();

    assemblySettings_.explodedAmount = 0.0f;
    selected_.reset();
    candidateSlot_.reset();

    assembly_.setSlots(slots);

    assemblyAnimations_.clear();
    assemblyElapsedSeconds_ = 0.0f;

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        Exhibit& exhibit = exhibits_[i];

        const bool isAssemblyPart =
            std::any_of(slots.begin(), slots.end(), [&exhibit](const AssemblySlot& slot) {
                return slot.partId == exhibit.id || slot.parentId == exhibit.id;
            });

        if (!isAssemblyPart) {
            continue;
        }

        assemblyAnimations_.push_back(AssemblyAnimation{i, startTransforms[i], initialExhibitTransforms_[i]});

        exhibit.transform = startTransforms[i];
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

std::optional<Transform> App::assemblyPreviewTransform() const
{
    const auto selected = selected_;
    const auto slotIndex = candidateSlot_;

    if (!selected.has_value() || !slotIndex.has_value()) {
        return std::nullopt;
    }

    const PartId& partId = exhibits_[*selected].id;

    // 실제 조립 관계를 변경하지 않고 최종 조립 위치를 계산한다.
    Assembly previewAssembly = assembly_;

    if (!previewAssembly.attach(partId, *slotIndex)) {
        return std::nullopt;
    }

    std::map<PartId, Transform> transforms;

    for (const Exhibit& exhibit : exhibits_) {
        transforms.emplace(exhibit.id, exhibit.transform);
    }

    const auto target = previewAssembly.worldTransform(partId, transforms);

    if (!target.has_value()) {
        return std::nullopt;
    }

    Transform preview = *target;
    const PartId root = previewAssembly.rootOf(partId);

    std::optional<float> lowestY;

    for (const Exhibit& exhibit : exhibits_) {
        if (previewAssembly.rootOf(exhibit.id) != root) {
            continue;
        }

        const auto worldTransform = previewAssembly.worldTransform(exhibit.id, transforms);

        if (!worldTransform.has_value()) {
            continue;
        }

        const Aabb bounds = exhibit.localBounds.transformed(worldTransform->matrix());

        if (!bounds.isEmpty() && (!lowestY.has_value() || bounds.min.y < *lowestY)) {
            lowestY = bounds.min.y;
        }
    }

    if (lowestY.has_value()) {
        preview.position.y -= *lowestY;
    }

    return preview;
}

void App::renderAssemblyPreview()
{
    const auto selected = selected_;

    if (!dragger_.isGrabbing() || !selected.has_value()) {
        return;
    }

    const auto preview = assemblyPreviewTransform();

    if (!preview.has_value()) {
        return;
    }

    const Exhibit& exhibit = exhibits_[*selected];

    Material material = exhibit.material;
    material.baseColor = kAssemblyPreviewColor;
    material.metallic = 0.0f;
    material.roughness = 0.6f;

    renderer_.drawTransparent(exhibit.mesh, material, preview->matrix(), kAssemblyPreviewOpacity);
}

std::vector<Transform> App::explodedDisplayTransforms() const
{
    std::vector<Transform> displayTransforms;
    displayTransforms.reserve(exhibits_.size());

    for (const Exhibit& exhibit : exhibits_) {
        displayTransforms.push_back(exhibit.transform);
    }

    const float amount = glm::clamp(assemblySettings_.explodedAmount, 0.0f, 1.0f);

    if (amount <= 0.0f || dragger_.isGrabbing() || !assemblyAnimations_.empty()) {
        return displayTransforms;
    }

    std::map<PartId, std::size_t> indexById;
    std::vector<PartId> roots;
    roots.reserve(exhibits_.size());

    std::vector<glm::vec3> directions(exhibits_.size(), glm::vec3(0.0f));
    std::map<PartId, float> liftsByRoot;

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        indexById.emplace(exhibits_[i].id, i);
        roots.push_back(assembly_.rootOf(exhibits_[i].id));
    }

    const auto& slots = assembly_.slots();

    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (!assembly_.isSlotOccupied(i)) {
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

    // 아래쪽으로 분해되는 부품이 바닥에 묻히지 않도록 조립체의 표시 높이를 보정한다.
    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        auto lift = liftsByRoot.find(roots[i]);

        if (lift == liftsByRoot.end()) {
            continue;
        }

        const Aabb bounds = exhibits_[i].localBounds.transformed(displayTransforms[i].matrix());

        if (!bounds.isEmpty()) {
            lift->second = glm::max(lift->second, -bounds.min.y);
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

void App::render()
{
    renderer_.beginFrame(orbitCamera_.camera(), lighting_, window_.framebufferSize(), settings_.clearColor);
    renderer_.draw(floor_, floorMaterial(), glm::mat4(1.0f));

    const std::vector<Transform> displayTransforms = explodedDisplayTransforms();

    for (std::size_t i = 0; i < exhibits_.size(); ++i) {
        const Exhibit& exhibit = exhibits_[i];
        const Material material = selected_ == i ? highlighted(exhibit.material) : exhibit.material;

        renderer_.draw(exhibit.mesh, material, displayTransforms[i].matrix());
    }

    renderAssemblyPreview();

    renderer_.endFrame();
    VE_GL_CHECK();
}

ui::AssemblyPanelInfo App::assemblyPanelInfo() const
{
    static const std::map<PartId, std::string> partNames{
        {"crankshaft", "Crankshaft + Flywheel + Timing Gear"},
        {"piston_assembly", "Piston + Connecting Rod"},
        {"oil_pan", "Oil Pan"},
        {"cylinder_head", "Cylinder Head"},
        {"valve", "Valve + Valve Spring"},
        {"camshaft", "Camshaft"},
        {"spark_plug", "Spark Plug"},
        {"intake_manifold", "Intake Manifold"},
        {"exhaust_manifold", "Exhaust Manifold"},
        {"head_cap", "Cylinder Head Cap"},
    };

    ui::AssemblyPanelInfo info;
    const auto& slots = assembly_.slots();

    info.totalSlots = slots.size();

    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (assembly_.isSlotOccupied(i)) {
            ++info.attachedSlots;
            continue;
        }

        const PartId& partId = slots[i].partId;
        const auto name = partNames.find(partId);

        info.remainingParts.push_back(name != partNames.end() ? name->second : partId);
    }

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

    if (assemblySettings_.autoAssembleRequested) {
        startAutoAssembly();
    } else if (assemblySettings_.disassembleAllRequested) {
        startDisassembly();
    }

    assemblySettings_.autoAssembleRequested = false;
    assemblySettings_.disassembleAllRequested = false;

    if (autoAssembling_ || !assemblyAnimations_.empty()) {
        assemblySettings_.explodedAmount = 0.0f;
    }
}

Ray App::cursorRay(const InputState& input) const
{
    const glm::mat4 viewProjection =
        orbitCamera_.camera().viewProjection(aspectRatio(window_.framebufferSize()));

    const glm::vec2 ndc = windowToNdc(input.cursorWindow, glm::vec2(window_.windowSize()));

    return rayThroughNdc(ndc, glm::inverse(viewProjection));
}