#include "wide_gameplay.h"

enum {
    curved_rise = 0x40,
    release_phase = 0x56,
    steps_before_gate = 8,
    space_jump_start = 0x6c,
    jump_phase = 0xd026,
    fall_phase = 0xd024,
};

/* Taper from the normal 2 px launch speed to 1 px at the apex. These
   steps still rise 24 px (6 in water with World's speed rounding). */
static const int8_t rise[] = {
    -2,-2,-2,-2,-2,-2,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
};

unsigned wide_heavy_jump_phase(unsigned phase) {
    if (phase >= curved_rise + sizeof rise && phase < release_phase)
        phase = release_phase;
    else if (phase >= release_phase + steps_before_gate - 1 && phase < space_jump_start - 2)
        phase = space_jump_start - 2;
    wr(jump_phase, phase);
    return phase;
}

/* World starts a walk-off at fall counter 1. The first eight moving
   updates drop 13 px, preserving the height where Space Jump opens. */
static uint8_t descent(unsigned step) {
    static const uint8_t speed[] = {0, 1,1,1,1, 2,2,2, 3,3,3};
    return step < sizeof speed ? speed[step] : 4;
}

uint8_t wide_heavy_jump_step(uint8_t original) {
    unsigned phase = rd(jump_phase);
    if (phase < curved_rise) return original;
    if (phase < release_phase) return rise[phase-curved_rise];
    unsigned step = phase < space_jump_start - 2 ? phase - release_phase
                  : steps_before_gate - 1 + phase - (space_jump_start - 2);
    return descent(step);
}

uint8_t wide_heavy_fall_step(void) {
    return descent(rd(fall_phase));
}
