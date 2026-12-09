#ifndef M2_WIDE_GAMEPLAY_H
#define M2_WIDE_GAMEPLAY_H
#include "logic.h"
#include "wide_map.h"

enum { WIDE_BODY = 13, AIM_SHOT = 14, LEDGE_BODY_FLAG = 64, LEDGE_FRAMES = 16 };
static inline int wide_custom_sprite(const uint8_t *obj) {
    return ((obj[3] & 15) == WIDE_BODY && obj[2] < 96) ||
           ((obj[3] & 15) == AIM_SHOT && (obj[2] == 0x7e || obj[2] == 0x98));
}
extern int view_y_offset;
extern const uint8_t wide_ledge_enabled, wide_slow_beep_enabled;
unsigned wide_wait_between_beeps(void);
unsigned wide_update_ledge(void);
void wide_reset_ledge(void);
int wide_ledge_frame(void);
unsigned aim_enabled(void);
unsigned emit_wide_pose(void);
void init_aim_shot(unsigned slot);
void rotate_aim_motion(unsigned position);
void mark_aim_shot(unsigned position);
void show_wide_sprite(volatile uint16_t *entry, const uint8_t *obj, unsigned bank, int y_offset);

static inline unsigned wide_playfield(void) {
    return rd(0xff9b) == 4 && rd(0xd08b) != 0x11 && !rd(0xd00e);
}

/* Unwrap OAM X around the center of the original camera. The GBA
   origin is 40 pixels further left and OAM X includes an 8-pixel bias. */
static inline int wide_sprite_x(uint8_t raw) {
    return (uint8_t)(raw + 40) - 8;
}
/* Metasprite offsets can cross the ambiguous part of the 8-bit ring.
   Cull each tile against its actor before narrowing the sum back to OAM. */
static inline uint8_t wide_enemy_tile_x(uint8_t anchor, int8_t offset) {
    int x = wide_sprite_x(anchor) + offset;
    return x <= -8 || x >= 240 ? 208 : anchor + offset;
}

static inline unsigned wide_collision_tile(unsigned original) {
    unsigned bank = rd(0xd058);
    if (bank < 9 || bank > 15) return original;
    unsigned cx = rd(0xffca) | rd(0xffcb) << 8;
    unsigned cy = rd(0xffc8) | rd(0xffc9) << 8;
    unsigned x = cx + (int8_t)(rd(0xc204) - 8 - cx);
    unsigned y = cy + (int8_t)(rd(0xc203) - 16 - cy);
    unsigned col = (x >> 4) & 255;
    unsigned left = ((cx - 120) >> 4) & 255;
    unsigned right = ((cx + 119) >> 4) & 255;
    if ((uint8_t)(col-left) > 1 && (uint8_t)(right-col) > 1) return original;
    const uint8_t *map = cartridge + bank*0x4000;
    unsigned screen = ((y >> 4) & 240) | (col >> 4);
    unsigned ptr = map[2*screen] | map[2*screen+1] << 8;
    if (ptr < 0x4000 || ptr > 0x7f00) return original;
    unsigned block = map[ptr-0x4000+(y & 240)+(col & 15)];
    return rd(0xda00+4*block+((y & 8) >> 2)+((x & 8) >> 3));
}
#endif
