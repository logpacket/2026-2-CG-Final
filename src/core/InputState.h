// 한 프레임의 마우스 입력. GLFW 없이 값만 담아서, 입력을 쓰는 로직을 창 없이 테스트할 수 있다.
#pragma once

#include <glm/vec2.hpp>

struct ButtonState {
    bool down = false;
    bool pressed = false;
    bool released = false;
};

struct InputState {
    glm::vec2 cursorWindow{0.0f};
    glm::vec2 cursorDeltaWindow{0.0f};
    float scrollSteps = 0.0f;
    ButtonState leftButton;
    ButtonState rightButton;
};

ButtonState nextButtonState(const ButtonState& previous, bool isDown);

// UI(ImGui) 가 마우스를 쓰고 있을 때 3D 장면에 넘길 입력. 이번 프레임에 새로 누른 버튼과 휠을 지운다.
// 장면에서 이미 시작한 드래그(down)와 떼기(released)는 그대로 두어, 커서가 UI 위로 지나가도 드래그가 이어진다.
InputState withoutNewMouseInput(InputState input);
