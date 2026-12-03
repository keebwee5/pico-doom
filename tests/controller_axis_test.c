#include "../firmware/controller/joystick_axis.h"

#include <assert.h>

int main(void)
{
    const int sign = JOYSTICK_INVERT_X ? -1 : 1;
    const int c = 2048;

    // Calibration keeps a plausible center and rejects a deflected or unwired stick.
    assert(joystick_center(1990) == 1990);
    assert(joystick_center(200) == JOYSTICK_ADC_MAX / 2);
    assert(joystick_center(4000) == JOYSTICK_ADC_MAX / 2);

    // Spring-center noise inside the dead zone stays neutral.
    for (int d = -JOYSTICK_DEAD_ZONE; d <= JOYSTICK_DEAD_ZONE; ++d)
        assert(joystick_axis(c + d, c) == 0);
    assert(joystick_axis(c + JOYSTICK_DEAD_ZONE + 20, c) == sign);

    // Rails and the edge margin saturate at the link limit.
    assert(joystick_axis(JOYSTICK_ADC_MAX, c) == sign * CONTROLLER_AXIS_MAX);
    assert(joystick_axis(JOYSTICK_ADC_MAX - JOYSTICK_EDGE, c) == sign * CONTROLLER_AXIS_MAX);
    assert(joystick_axis(0, c) == -sign * CONTROLLER_AXIS_MAX);
    assert(joystick_axis(JOYSTICK_EDGE, c) == -sign * CONTROLLER_AXIS_MAX);

    // Symmetric deflection gives a symmetric, monotonic turn for off-center calibrations too.
    for (int center = JOYSTICK_CENTER_MIN; center <= JOYSTICK_CENTER_MAX; center += 409) {
        int previous = -CONTROLLER_AXIS_MAX - 1;
        for (int s = 0; s <= JOYSTICK_ADC_MAX; ++s) {
            int axis = sign * joystick_axis(s, center);
            assert(axis >= -CONTROLLER_AXIS_MAX && axis <= CONTROLLER_AXIS_MAX);
            assert(axis >= previous);
            previous = axis;
        }
    }
    assert(joystick_axis(c + 900, c) == -joystick_axis(c - 900, c));
    return 0;
}
