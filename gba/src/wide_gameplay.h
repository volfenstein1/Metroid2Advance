#ifndef M2_WIDE_GAMEPLAY_H
#define M2_WIDE_GAMEPLAY_H
#include "logic.h"
#include "wide_map.h"

enum { AIM_DOWN = 1u << 10 }; /* Latched input above the ten hardware key bits. */
enum { WIDE_BODY = 13, AIM_SHOT = 14, LEDGE_BODY_FLAG = 64, LEDGE_FRAMES = 5 };
static inline int wide_custom_sprite(const uint8_t *obj) {
    return ((obj[3] & 15) == WIDE_BODY && obj[2] < 96) ||
           ((obj[3] & 15) == AIM_SHOT && (obj[2] == 0x7e || obj[2] == 0x98));
}
extern int view_x_offset, view_y_offset;
extern int wide_enemy_draw_x;
void wide_reset_enemy(unsigned actor);
int wide_enemy_x(unsigned actor, uint8_t raw);
uint8_t wide_enemy_deactivation_x(void);
extern const uint8_t wide_ledge_enabled, wide_slow_beep_enabled;
extern const uint8_t wide_heavy_physics_enabled;
extern const uint8_t wide_projectile_fx_enabled;
extern const uint8_t wide_arrival_enabled;
extern unsigned arrival_frame;
unsigned wide_on_arrival_platform(void);
enum { arrival_touchdown = 96, arrival_lift = 112, arrival_roof = 160 };
unsigned wide_heavy_jump_phase(unsigned phase);
uint8_t wide_heavy_jump_step(uint8_t original);
uint8_t wide_heavy_fall_step(void);
unsigned wide_wait_between_beeps(void);
unsigned wide_update_ledge(void);
void wide_reset_ledge(void);
int wide_ledge_frame(void);
unsigned wide_spider_return(void);
unsigned aim_enabled(void);
unsigned emit_wide_pose(void);
void init_aim_shot(unsigned slot);
void rotate_aim_motion(unsigned position);
void mark_aim_shot(unsigned position);
void show_wide_sprite(volatile uint16_t *entry, const uint8_t *obj, unsigned bank, int y_offset);
const uint8_t *wide_aim_bounds(unsigned tile);
void wide_record_ice_impact(void);
void wide_init_projectile_fx(void);
void wide_reset_projectile_fx(void);
void wide_record_projectile_fx(unsigned position);
void wide_present_projectile_fx(unsigned objects_visible);

static inline unsigned wide_playfield(void) {
    return rd(0xff9b) == 4 && rd(0xd08b) != 0x11 && !rd(0xd00e);
}

/* Unwrap OAM X around the center of the original camera. The GBA
   origin is 40 pixels further left and OAM X includes an 8-pixel bias. */
static inline int wide_sprite_x(uint8_t raw) {
    return (uint8_t)(raw + 40 + view_x_offset) - 8;
}
/* Metasprite offsets can cross the ambiguous part of the 8-bit ring.
   Cull each tile against its actor before narrowing the sum back to OAM. */
static inline uint8_t wide_enemy_tile_x(uint8_t anchor, int8_t offset) {
    int x = wide_enemy_draw_x + offset;
    return x <= -8 || x >= 240 ? 213 - view_x_offset : anchor + offset;
}

static inline unsigned wide_collision_tile(unsigned original) {
    unsigned bank = rd(0xd058);
    if (bank < 9 || bank > 15) return original;
    unsigned cx = rd(0xffca) | rd(0xffcb) << 8;
    unsigned cy = rd(0xffc8) | rd(0xffc9) << 8;
    unsigned display_cx = cx - view_x_offset;
    unsigned x = display_cx + (int8_t)(rd(0xc204) - 8 - display_cx);
    unsigned y = cy + (int8_t)(rd(0xc203) - 16 - cy);
    unsigned col = (x >> 4) & 255;
    unsigned left = ((cx - 120) >> 4) & 255;
    unsigned right = ((cx + 119) >> 4) & 255;
    if ((uint8_t)(col-left) > 1 && (uint8_t)(right-col) > 1) {
        /* The original streamer owns the central columns, including freshly
           destroyed blocks. Read the cartridge only in the extended view. */
        if (!view_x_offset || (uint8_t)(col-left) <= (uint8_t)(right-left)) return original;
        unsigned first = (display_cx-120) >> 4, last = (display_cx+119) >> 4;
        if ((uint8_t)(col-first) > (uint8_t)(last-first)) return original;
    }
    const uint8_t *map = cartridge + bank*0x4000;
    unsigned screen = ((y >> 4) & 240) | (col >> 4);
    unsigned ptr = map[2*screen] | map[2*screen+1] << 8;
    if (ptr < 0x4000 || ptr > 0x7f00) return original;
    unsigned block = map[ptr-0x4000+(y & 240)+(col & 15)];
    return rd(0xda00+4*block+((y & 8) >> 2)+((x & 8) >> 3));
}
#endif
