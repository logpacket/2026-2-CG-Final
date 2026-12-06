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

InputState withoutNewMouseInput(InputState input);
