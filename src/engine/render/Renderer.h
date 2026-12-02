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

// 확장: 그림자처럼 패스가 늘면 패스마다 함수를 나누고, beginFrame 은 공통 상태만 맡게 한다.
// 주의: GL 셰이더를 가지므로 App 에서 window_ 아래에 선언한다.
//       draw 는 beginFrame 과 endFrame 사이에서만 부른다. 순서를 어기면 Debug 빌드의 assert 가 멈춘다.
class Renderer {
public:
    Renderer();

    // 뷰포트, 지우기, 깊이 테스트, 뒷면 컬링을 설정하고 카메라와 조명 값을 셰이더에 넣는다.
    // clearColor 는 화면에 보이는 색(sRGB)이다.
    void beginFrame(const Camera& camera, const Lighting& lighting, const glm::ivec2& framebufferSize,
                    const glm::vec3& clearColor);
    void draw(const Mesh& mesh, const Material& material, const glm::mat4& model);
    // 패스를 끝내고 이 패스에서 쌓인 GL 오류를 확인한다.
    void endFrame();

private:
    Shader shader_;
    bool inFrame_ = false;  // beginFrame 과 endFrame 사이다
};
