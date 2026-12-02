#include "core/InputState.h"

#include "TestFramework.h"

TEST_CASE(buttonPressAndReleaseLastOneFrame)
{
    ButtonState state;
    state = nextButtonState(state, true);
    CHECK(state.down && state.pressed && !state.released);

    state = nextButtonState(state, true);
    CHECK(state.down && !state.pressed && !state.released);

    state = nextButtonState(state, false);
    CHECK(!state.down && !state.pressed && state.released);

    state = nextButtonState(state, false);
    CHECK(!state.down && !state.pressed && !state.released);
}

TEST_CASE(mouseInputOverUiDropsNewClicksButKeepsDrags)
{
    InputState input;
    input.leftButton = nextButtonState(ButtonState{}, true);               // 이번 프레임에 눌렀다
    input.rightButton = nextButtonState(nextButtonState({}, true), true);  // 장면에서 시작해 누르고 있다
    input.scrollSteps = 2.0f;

    const InputState scene = withoutNewMouseInput(input);
    CHECK(!scene.leftButton.pressed);
    CHECK(scene.rightButton.down);
    CHECK(scene.scrollSteps == 0.0f);
}
