#include "engine/render/Renderer.h"

#include "core/AssetPath.h"
#include "engine/gfx/GlCheck.h"

#include <glad/glad.h>
#include <glm/exponential.hpp>
#include <glm/matrix.hpp>

#include <cassert>

namespace {

constexpr float kGamma = 2.2f;

glm::vec3 srgbToLinear(const glm::vec3& color)
{
    return glm::pow(color, glm::vec3(kGamma));
}

}  // namespace

Renderer::Renderer() : shader_(assetPath("shaders/pbr.vert"), assetPath("shaders/pbr.frag")) {}

void Renderer::beginFrame(const Camera& camera, const Lighting& lighting, const glm::ivec2& framebufferSize,
                          const glm::vec3& clearColor)
{
    assert(!inFrame_);
    inFrame_ = true;

    glViewport(0, 0, framebufferSize.x, framebufferSize.y);
    glDepthMask(GL_TRUE);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // 주의: ImGui 가 매 프레임 GL 상태를 바꾸므로 앞의 상태를 가정하지 않고 매번 다시 설정한다.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);

    shader_.bind();
    shader_.setMat4("uViewProjection", camera.viewProjection(aspectRatio(framebufferSize)));
    shader_.setVec3("uCameraPositionWorld", camera.position);
    shader_.setVec3("uLightDirectionWorld", lighting.directional.direction);
    shader_.setVec3("uLightColor", srgbToLinear(lighting.directional.color) * lighting.directional.intensity);
    shader_.setVec3("uAmbientSkyColor", srgbToLinear(lighting.ambientSkyColor));
    shader_.setVec3("uAmbientGroundColor", srgbToLinear(lighting.ambientGroundColor));
    shader_.setFloat("uExposure", lighting.exposure);
}

void Renderer::draw(const Mesh& mesh, const Material& material, const glm::mat4& model)
{
    assert(inFrame_);
    drawMesh(mesh, material, model, 1.0f);
}

void Renderer::drawTransparent(const Mesh& mesh, const Material& material, const glm::mat4& model,
                               float opacity)
{
    assert(inFrame_);

    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    drawMesh(mesh, material, model, opacity);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::drawMesh(const Mesh& mesh, const Material& material, const glm::mat4& model, float opacity)
{
    shader_.setMat4("uModel", model);
    shader_.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    shader_.setVec3("uBaseColor", srgbToLinear(material.baseColor));
    shader_.setFloat("uMetallic", material.metallic);
    shader_.setFloat("uRoughness", material.roughness);
    shader_.setFloat("uOpacity", opacity);
    mesh.draw();
}

void Renderer::endFrame()
{
    assert(inFrame_);
    inFrame_ = false;
    VE_GL_CHECK();
}