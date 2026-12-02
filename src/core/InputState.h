// 한 프레임의 마우스 입력. GLFW 없이 값만 담아서, 입력을 쓰는 로직을 창 없이 테스트할 수 있다.
#pragma once

#include <glm/vec2.hpp>

struct ButtonState {
    bool down = false;      // 지금 눌려 있다
    bool pressed = false;   // 이번 프레임에 눌렸다
    bool released = false;  // 이번 프레임에 떼어졌다
};

struct InputState {
    glm::vec2 cursorWindow{0.0f};  // 창 왼쪽 위가 (0, 0) 인 창 좌표. Retina 에서도 프레임버퍼 픽셀이 아니다
    glm::vec2 cursorDeltaWindow{0.0f};  // 지난 프레임 이후 커서가 움직인 양
    float scrollSteps = 0.0f;           // 휠을 위로 굴리면 +
    ButtonState leftButton;
    ButtonState rightButton;
};

// 지난 프레임의 상태와 지금 눌려 있는지로 이번 프레임의 버튼 상태를 만든다.
ButtonState nextButtonState(const ButtonState& previous, bool isDown);

// UI(ImGui) 가 마우스를 쓰고 있을 때 3D 장면에 넘길 입력. 이번 프레임에 새로 누른 버튼과 휠을 지운다.
// 장면에서 이미 시작한 드래그(down)와 떼기(released)는 그대로 두어, 커서가 UI 위로 지나가도 드래그가 이어진다.
InputState withoutNewMouseInput(InputState input);
