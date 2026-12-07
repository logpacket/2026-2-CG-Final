// 장면을 PBR(Cook-Torrance) 셰이더로 그린다 (assets/shaders/pbr.*).
// 프레임마다 beginFrame → 물체마다 draw → endFrame 순서로 부른다.
#pragma once

#include "engine/gfx/Material.h"
#include "engine/gfx/Mesh.h"
#include "engine/gfx/Shader.h"
#include "engine/gfx/ShadowMap.h"
#include "engine/render/Lighting.h"
#include "engine/scene/Camera.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <vector>

// 그림자: castsShadow 인 스포트라이트마다 그림자 맵을 그리고(광원 시점 깊이), pbr.frag 에서 그 광원의 빛에
//         가시성(0~1)을 곱한다. 그림자 맵에는 물체가 다 모여야 그릴 수 있으므로, draw 는 목록에 쌓기만 하고
//         실제로 그리는 것은 endFrame 이 한다 (그림자 패스 → 본 패스).
// 주의: draw 에 넘긴 Mesh 와 Material 의 텍스처는 endFrame 까지 살아 있어야 한다.
//       반투명(drawTransparent) 물체는 그림자를 드리우지 않는다.
//       drawXray 물체는 맨 마지막에 그리고, 서로 겹쳐도 카메라에 가장 가까운 면 한 겹만 비친다.
//       그래서 X-ray 물체보다 앞에 있는 반투명 물체에도 X-ray 물체가 옅게 덮인다.
class Renderer {
public:
    Renderer();

    void beginFrame(const Camera& camera, const Lighting& lighting, const glm::ivec2& framebufferSize,
                    const glm::vec3& clearColor);
    void draw(const Mesh& mesh, const Material& material, const glm::mat4& model);
    void drawTransparent(const Mesh& mesh, const Material& material, const glm::mat4& model, float opacity);
    void drawXray(const Mesh& mesh, const Material& material, const glm::mat4& model, float amount);
    void endFrame();

private:
    struct DrawCall {
        const Mesh* mesh = nullptr;
        Material material;
        glm::mat4 model{1.0f};
        float opacity = 1.0f;
        float xray = 0.0f;

        bool isOpaque() const { return opacity >= 1.0f && xray <= 0.0f; }
        bool isXray() const { return xray > 0.0f; }
    };

    // uLocalLights[i] 의 각 멤버 uniform 이름. 매 프레임 문자열을 만들지 않도록 미리 만들어 둔다.
    struct LocalLightUniforms {
        std::string position;
        std::string direction;
        std::string color;
        std::string range;
        std::string cosInner;
        std::string cosOuter;
        std::string sourceRadius;
        std::string shadowIndex;
    };

    // uShadows[i] 의 멤버 uniform 이름
    struct ShadowUniforms {
        std::string viewProjection;
        std::string texelAngle;
    };

    // 광원마다 그림자 맵 장 번호를 돌려준다 (그림자가 없으면 -1)
    std::vector<int> renderShadowMaps();
    void renderScene(const std::vector<int>& shadowIndices);
    void setLocalLights(const std::vector<LocalLight>& lights, const std::vector<int>& shadowIndices);
    void drawMesh(const DrawCall& call);
    void renderXray();

    Shader shader_;
    Shader shadowShader_;
    ShadowMap shadowMap_;
    std::vector<LocalLightUniforms> localLightUniforms_;
    std::vector<ShadowUniforms> shadowUniforms_;

    // 이번 프레임 (beginFrame 에서 받고 endFrame 에서 그린다)
    std::vector<DrawCall> drawCalls_;
    Camera camera_;
    Lighting lighting_;
    glm::ivec2 framebufferSize_{0};
    glm::vec3 clearColor_{0.0f};
    bool inFrame_ = false;
};
