// GLFW 창과 OpenGL 4.1 Core 컨텍스트를 만들고 GLAD 로 GL 함수 주소를 가져온다.
#pragma once

#include "core/InputState.h"

#include <glm/vec2.hpp>

#include <string>

struct GLFWwindow;

// 확장: 전체 화면 전환, 새 입력 같은 기능은 이 클래스에 함수로 추가한다.
// 주의: GLFW 는 프로그램에서 한 번만 초기화해야 하므로 복사와 이동을 막아 두었다.
//       GLFW 입력 콜백은 ImGuiLayer 보다 먼저 등록해야 ImGui 가 자기 콜백 뒤에 이어서 불러 준다.
class Window {
public:
    Window(int width, int height, const std::string& title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    bool shouldClose() const;
    void requestClose();
    // 이벤트를 처리하고 input() 을 이번 프레임 값으로 바꾼다.
    void pollEvents();
    void waitEvents();
    void swapBuffers();

    void setVSync(bool enabled);
    bool isVSync() const { return vsync_; }

    // glViewport 에는 이 값을 쓴다. 픽셀 단위라서 macOS Retina 에서는 창 크기의 2배다.
    glm::ivec2 framebufferSize() const;
    // 커서 좌표(InputState::cursorWindow)와 같은 단위의 창 크기
    glm::ivec2 windowSize() const;
    bool isMinimized() const;
    // glfwKey 는 GLFW_KEY_* 값이다. 어떤 키에 어떤 동작을 붙일지는 부르는 쪽이 정한다.
    bool isKeyDown(int glfwKey) const;

    const InputState& input() const { return input_; }

    GLFWwindow* handle() const { return window_; }

private:
    void updateInput();
    static void onScroll(GLFWwindow* window, double xOffset, double yOffset);

    GLFWwindow* window_ = nullptr;
    bool vsync_ = true;
    InputState input_;
    float pendingScrollSteps_ = 0.0f;  // 스크롤 콜백이 다음 updateInput 까지 모아 둔다
    bool cursorKnown_ = false;         // 첫 프레임에는 이전 커서 위치가 없어 이동량을 0 으로 둔다
};
