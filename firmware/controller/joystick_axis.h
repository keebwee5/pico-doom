#ifndef JOYSTICK_AXIS_H
#define JOYSTICK_AXIS_H

#include "../input/controller_link.h"

// 1 when the module reads lower voltage to the right; set from CMake.
#ifndef JOYSTICK_INVERT_X
#define JOYSTICK_INVERT_X 0
#endif

enum {
    JOYSTICK_ADC_MAX = 4095,
    JOYSTICK_CENTER_MIN = 1024, JOYSTICK_CENTER_MAX = 3071,
    JOYSTICK_DEAD_ZONE = 160,
    // Many thumbsticks stop short of the rails; full turn starts this far from them.
    JOYSTICK_EDGE = 64
};

static inline int joystick_center(int average)
{
    if (average < JOYSTICK_CENTER_MIN || average > JOYSTICK_CENTER_MAX)
        return JOYSTICK_ADC_MAX / 2;
    return average;
}

// Maps a filtered ADC sample to [-CONTROLLER_AXIS_MAX, CONTROLLER_AXIS_MAX], positive turns right.
static inline int joystick_axis(int sample, int center)
{
    int offset = sample - center;
    int magnitude = (offset < 0 ? -offset : offset) - JOYSTICK_DEAD_ZONE;
    if (magnitude <= 0)
        return 0;

    int span = offset > 0 ? JOYSTICK_ADC_MAX - JOYSTICK_EDGE - center
                          : center - JOYSTICK_EDGE;
    int travel = span - JOYSTICK_DEAD_ZONE;
    int axis = magnitude >= travel ? CONTROLLER_AXIS_MAX
                                   : magnitude * CONTROLLER_AXIS_MAX / travel;
    if (offset < 0)
        axis = -axis;
    return JOYSTICK_INVERT_X ? -axis : axis;
}
#endif
