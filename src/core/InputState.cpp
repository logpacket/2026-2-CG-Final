#include "core/InputState.h"

ButtonState nextButtonState(const ButtonState& previous, bool isDown)
{
    ButtonState next;
    next.down = isDown;
    next.pressed = isDown && !previous.down;
    next.released = !isDown && previous.down;
    return next;
}
