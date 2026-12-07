#include "engine/render/Renderer.h"

#include "core/AssetPath.h"
#include "core/math/Aabb.h"
#include "engine/gfx/GlCheck.h"
#include "engine/gfx/Texture.h"
#include "engine/render/ShadowMath.h"

#include <glad/glad.h>
#include <glm/exponential.hpp>
#include <glm/geometric.hpp>
#include <glm/matrix.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <string>

namespace {

constexpr float kGamma = 2.2f;
constexpr int kBaseColorMapUnit = 0;
constexpr int kShadowMapUnit = 1;
constexpr int kShadowMapSize = 1024;  // 텍셀 하나가 받침대 위에서 약 1 cm 를 덮는다
// 그림자 맵에 깊이를 그릴 때 기울기에 비례해 조금 뒤로 민다. 표면이 자기 그림자에 가려 줄무늬가 생기는 것(섀도 애크니)을 막는다.
constexpr float kShadowSlopeOffset = 2.0f;
constexpr float kShadowConstantOffset = 4.0f;
constexpr float kXrayShadowCutoff = 0.5f;

glm::vec3 srgbToLinear(const glm::vec3& color)
{
    return glm::pow(color, glm::vec3(kGamma));
}

// ImGui 가 매 프레임 GL 상태를 바꾸므로 앞의 상태를 가정하지 않고 그릴 때마다 다시 설정한다.
void setOpaqueState()
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

void setBlendState()
{
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
}

}  // namespace

Renderer::Renderer()
    : shader_(assetPath("shaders/pbr.vert"), assetPath("shaders/pbr.frag")),
      shadowShader_(assetPath("shaders/shadow.vert"), assetPath("shaders/shadow.frag")),
      shadowMap_(kShadowMapSize, static_cast<int>(kMaxShadowCasters))
{
    localLightUniforms_.reserve(kMaxLocalLights);
    for (std::size_t i = 0; i < kMaxLocalLights; ++i) {
        const std::string prefix = "uLocalLights[" + std::to_string(i) + "].";
        localLightUniforms_.push_back({prefix + "positionWorld", prefix + "directionWorld", prefix + "color",
                                       prefix + "rangeMeters", prefix + "cosInner", prefix + "cosOuter",
                                       prefix + "sourceRadius", prefix + "shadowIndex"});
    }
    shadowUniforms_.reserve(kMaxShadowCasters);
    for (std::size_t i = 0; i < kMaxShadowCasters; ++i) {
        const std::string prefix = "uShadows[" + std::to_string(i) + "].";
        shadowUniforms_.push_back({prefix + "viewProjection", prefix + "texelAngle"});
    }
}

void Renderer::beginFrame(const Camera& camera, const Lighting& lighting, const glm::ivec2& framebufferSize,
                          const glm::vec3& clearColor)
{
    assert(!inFrame_);
    inFrame_ = true;
    camera_ = camera;
    lighting_ = lighting;
    framebufferSize_ = framebufferSize;
    clearColor_ = clearColor;
    drawCalls_.clear();
}

void Renderer::draw(const Mesh& mesh, const Material& material, const glm::mat4& model)
{
    assert(inFrame_);
    drawCalls_.push_back({&mesh, material, model, 1.0f});
}

void Renderer::drawTransparent(const Mesh& mesh, const Material& material, const glm::mat4& model,
                               float opacity)
{
    assert(inFrame_);
    drawCalls_.push_back({&mesh, material, model, opacity});
}

void Renderer::drawXray(const Mesh& mesh, const Material& material, const glm::mat4& model, float amount)
{
    assert(inFrame_);
    drawCalls_.push_back({&mesh, material, model, 1.0f, std::clamp(amount, 0.0f, 1.0f)});
}

void Renderer::endFrame()
{
    assert(inFrame_);
    inFrame_ = false;
    const std::vector<int> shadowIndices = renderShadowMaps();
    renderScene(shadowIndices);
    drawCalls_.clear();
    VE_GL_CHECK();
}

std::vector<int> Renderer::renderShadowMaps()
{
    std::vector<int> shadowIndices(lighting_.localLights.size(), -1);
    setOpaqueState();
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(kShadowSlopeOffset, kShadowConstantOffset);
    shadowShader_.bind();

    int nextLayer = 0;
    for (std::size_t i = 0; i < lighting_.localLights.size() && i < kMaxLocalLights; ++i) {
        const LocalLight& light = lighting_.localLights[i];
        if (!light.castsShadow || nextLayer >= shadowMap_.layerCount()) {
            continue;
        }
        shadowMap_.bindLayerForWriting(nextLayer);
        glClear(GL_DEPTH_BUFFER_BIT);
        shadowShader_.setMat4("uLightViewProjection", spotShadowViewProjection(light));
        for (const DrawCall& call : drawCalls_) {
            if (call.opacity < 1.0f || call.xray >= kXrayShadowCutoff) {
                continue;  // 반투명은 그림자를 드리우지 않는다
            }
            // 원뿔 밖 물체는 이 광원의 빛을 가리지 못하므로 건너뛴다
            const Aabb bounds = call.mesh->localBounds().transformed(call.model);
            if (!sphereTouchesSpotCone(bounds.center(), 0.5f * glm::length(bounds.size()), light)) {
                continue;
            }
            shadowShader_.setMat4("uModel", call.model);
            call.mesh->draw();
        }
        shadowIndices[i] = nextLayer;
        ++nextLayer;
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return shadowIndices;
}

void Renderer::renderScene(const std::vector<int>& shadowIndices)
{
    glViewport(0, 0, framebufferSize_.x, framebufferSize_.y);
    setOpaqueState();
    glClearColor(clearColor_.r, clearColor_.g, clearColor_.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    shader_.bind();
    shader_.setMat4("uViewProjection", camera_.viewProjection(aspectRatio(framebufferSize_)));
    shader_.setVec3("uCameraPositionWorld", camera_.position);
    shader_.setVec3("uLightDirectionWorld", lighting_.directional.direction);
    shader_.setVec3("uLightColor", srgbToLinear(lighting_.directional.color) * lighting_.directional.intensity);
    shader_.setVec3("uAmbientSkyColor", srgbToLinear(lighting_.ambientSkyColor));
    shader_.setVec3("uAmbientGroundColor", srgbToLinear(lighting_.ambientGroundColor));
    shader_.setFloat("uExposure", lighting_.exposure);
    shader_.setInt("uBaseColorMap", kBaseColorMapUnit);
    shader_.setInt("uShadowMaps", kShadowMapUnit);
    shadowMap_.bindForReading(kShadowMapUnit);
    setLocalLights(lighting_.localLights, shadowIndices);

    for (const DrawCall& call : drawCalls_) {
        if (call.isOpaque()) {
            drawMesh(call);
        }
    }

    setBlendState();
    for (const DrawCall& call : drawCalls_) {
        if (call.opacity < 1.0f) {
            drawMesh(call);
        }
    }

    renderXray();
    setOpaqueState();
}

void Renderer::renderXray()
{
    const auto xray = [](const DrawCall& call) { return call.isXray(); };
    if (std::none_of(drawCalls_.begin(), drawCalls_.end(), xray)) {
        return;
    }

    // 주의: 깊이를 먼저 채워야 외피 안쪽 면(실린더 벽 등)이 겹쳐 비치지 않는다.
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    for (const DrawCall& call : drawCalls_) {
        if (call.isXray()) {
            drawMesh(call);
        }
    }

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    // 주의: 맞닿은 외피 면은 깊이가 같아 둘 다 통과하므로, 스텐실로 픽셀마다 한 번만 섞는다.
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glStencilFunc(GL_EQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
    setBlendState();
    for (const DrawCall& call : drawCalls_) {
        if (call.isXray()) {
            drawMesh(call);
        }
    }
}

void Renderer::drawMesh(const DrawCall& call)
{
    const Material& material = call.material;
    shader_.setMat4("uModel", call.model);
    shader_.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(call.model))));
    shader_.setVec3("uBaseColor", srgbToLinear(material.baseColor));
    shader_.setFloat("uMetallic", material.metallic);
    shader_.setFloat("uRoughness", material.roughness);
    shader_.setFloat("uOpacity", call.opacity);
    shader_.setFloat("uXray", call.xray);

    const bool hasBaseColorMap = material.baseColorMap != nullptr;
    shader_.setInt("uHasBaseColorMap", hasBaseColorMap ? 1 : 0);
    if (hasBaseColorMap) {
        material.baseColorMap->bind(kBaseColorMapUnit);
        shader_.setFloat("uBaseColorMapStrength", material.baseColorMapStrength);
        shader_.setFloat("uBaseColorMapMeters", material.baseColorMapMeters);
    }

    call.mesh->draw();
}

void Renderer::setLocalLights(const std::vector<LocalLight>& lights, const std::vector<int>& shadowIndices)
{
    assert(lights.size() <= kMaxLocalLights);
    const std::size_t count = std::min(lights.size(), kMaxLocalLights);
    shader_.setInt("uLocalLightCount", static_cast<int>(count));
    for (std::size_t i = 0; i < count; ++i) {
        const LocalLight& light = lights[i];
        const LocalLightUniforms& names = localLightUniforms_[i];
        shader_.setVec3(names.position, light.position);
        shader_.setVec3(names.direction, glm::normalize(light.direction));
        shader_.setVec3(names.color, srgbToLinear(light.color) * light.intensity);
        shader_.setFloat(names.range, light.rangeMeters);
        shader_.setFloat(names.cosInner, std::cos(light.innerConeRadians));
        shader_.setFloat(names.cosOuter, std::cos(light.outerConeRadians));
        shader_.setFloat(names.sourceRadius, light.sourceRadiusMeters);

        const int shadowIndex = shadowIndices[i];
        shader_.setInt(names.shadowIndex, shadowIndex);
        if (shadowIndex >= 0) {
            const ShadowUniforms& shadow = shadowUniforms_[static_cast<std::size_t>(shadowIndex)];
            shader_.setMat4(shadow.viewProjection, spotShadowViewProjection(light));
            shader_.setFloat(shadow.texelAngle, spotShadowTexelAngle(light, shadowMap_.size()));
        }
    }
}
