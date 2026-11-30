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
