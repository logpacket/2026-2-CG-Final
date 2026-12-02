// Blinn-Phong 셰이더 하나로 장면을 그린다. 프레임마다 beginFrame → 물체마다 draw → endFrame 순서로 부른다.
#pragma once

#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/gfx/Shader.h"
#include "engine/render/Lighting.h"
#include "engine/scene/Camera.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

class Renderer {
public:
    Renderer();

    void beginFrame(const Camera& camera, const Lighting& lighting, const glm::ivec2& framebufferSize,
                    const glm::vec3& clearColor);
    void draw(const Mesh& mesh, const Material& material, const glm::mat4& model);
    void endFrame();

private:
    Shader shader_;
    bool inFrame_ = false;
};
