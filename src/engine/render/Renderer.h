// 장면을 PBR(Cook-Torrance) 셰이더로 그린다 (assets/shaders/pbr.*).
// 프레임마다 beginFrame → 물체마다 draw → endFrame 순서로 부른다.
#pragma once

#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/gfx/Shader.h"
#include "engine/render/Lighting.h"
#include "engine/scene/Camera.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <vector>

// 확장: 그림자(A 담당)는 pbr.frag 의 directLight() 결과에 가시성을 곱하는 식으로 넣는다.
//       그림자 맵과 광원 행렬 uniform 은 beginFrame 에서 넘긴다.
class Renderer {
public:
    Renderer();

    void beginFrame(const Camera& camera, const Lighting& lighting, const glm::ivec2& framebufferSize,
                    const glm::vec3& clearColor);
    void draw(const Mesh& mesh, const Material& material, const glm::mat4& model);
    void drawTransparent(const Mesh& mesh, const Material& material, const glm::mat4& model, float opacity);
    void endFrame();

private:
    // uLocalLights[i] 의 각 멤버 uniform 이름. 매 프레임 문자열을 만들지 않도록 미리 만들어 둔다.
    struct LocalLightUniforms {
        std::string position;
        std::string direction;
        std::string color;
        std::string range;
        std::string cosInner;
        std::string cosOuter;
        std::string sourceRadius;
    };

    void setLocalLights(const std::vector<LocalLight>& lights);
    void drawMesh(const Mesh& mesh, const Material& material, const glm::mat4& model, float opacity);

    Shader shader_;
    std::vector<LocalLightUniforms> localLightUniforms_;
    bool inFrame_ = false;
};