#include "wide_gameplay.h"
#include "projectile_art.h"

/* Three native OBJ entries beyond the save border, with sixteen tiles each
   beyond the two diagonal shot tiles. Bank 7's ordinary colors use inks 0–3. */
enum { first_obj = 111, first_tile = 578, fx_bank = 7, first_ink = 4, shot_limit = 3 };
enum { power, ice, wave, spazer, plasma, missile };

struct shot_effect {
    uint32_t shadow;
    uint8_t offset, style, age;
    int8_t dx, dy;
};
static struct shot_effect shots[shot_limit] __attribute__((section(".ewram")));
static unsigned shot_count __attribute__((section(".ewram")));

/* The three shots can land independently. Keep the contact in room coordinates
   so the crystal survives deletion of the projectile and scrolls with the room. */
enum { impact_obj = first_obj + shot_limit, impact_tile = first_tile + 16*shot_limit };
struct ice_impact {
    uint16_t x, y;
    uint8_t born, active;
};
static struct ice_impact impacts[shot_limit] __attribute__((section(".ewram")));
static unsigned next_impact __attribute__((section(".ewram")));

static uint16_t camera_word(unsigned address) {
    return rd(address) | rd(address+1) << 8;
}

void wide_record_ice_impact(void) {
    /* World's enemy hit test compared these camera-relative contact pixels. */
    impacts[next_impact] = (struct ice_impact){
        camera_word(0xffca) + (int8_t)(rd(0xff99)-88),
        camera_word(0xffc8) + (int8_t)(rd(0xff98)-88),
        rd(0xff97), 1
    };
    if (++next_impact == shot_limit) next_impact = 0;
}

static uint32_t oam_word(const uint8_t *bytes) {
    uint32_t word;
    __builtin_memcpy(&word, __builtin_assume_aligned(bytes, 4), sizeof word);
    return word;
}

void wide_reset_projectile_fx(void) {
    shot_count = 0;
}

void wide_record_projectile_fx(unsigned position) {
    /* World has passed its viewport checks. HL still points to this
       projectile's X at slot+3, and the next DMG OAM offset is ready. */
    unsigned type = rd(position-3);
    unsigned age = rd(position+2), offset = rd(0xff8d);
    if ((type > plasma && type != 8) || offset >= 160 || shot_count >= shot_limit)
        return;
    /* World's Wave handler advances its transverse phase instead of saving
       the age byte. Use that phase to animate the wake. */
    if (type == wave) age = rd(position+1);
    else {
        /* Let the split beams leave the barrel before drawing three wakes. */
        const unsigned launch_age = type == 8 ? 13 : type == spazer || type == plasma ? 6 : 3;
        if (age < launch_age) return;
    }
    unsigned direction = rd(position-2), aim = rd(position+3);
    int dx = (direction == 1) - (direction == 2);
    int dy = (direction == 8) - (direction == 4);
    if (!dx && !dy) return;
    if (dx && (aim == 1 || aim == 2)) dy = aim == 1 ? -1 : 1;
    shots[shot_count++] = (struct shot_effect){
        oam_word(ram + 0x7fc4), offset, type == 8 ? missile : type, age, dx, dy
    };
}

void wide_init_projectile_fx(void) {
#define RGB5(r, g, b) ((r) | (g) << 5 | (b) << 10)
    static const uint16_t colors[][2] = {
        [power]   = {RGB5(23,16,6), RGB5(11,7,3)},
        [ice]     = {RGB5(19,27,30), RGB5(8,16,21)},
        [wave]    = {RGB5(16,16,27), RGB5(9,9,18)},
        [spazer]  = {RGB5(19,12,6), RGB5(13,8,4)},
        [plasma]  = {RGB5(12,21,6), RGB5(8,14,5)},
        [missile] = {RGB5(26,12,5), RGB5(12,13,15)},
    };
#undef RGB5
    volatile uint32_t *tiles = (volatile uint32_t *)0x06010000 + impact_tile*8;
    for (unsigned phase = 0; phase < sizeof impact_tiles / sizeof *impact_tiles; phase++)
        for (unsigned word = 0; word < 128; word++) *tiles++ = impact_tiles[phase][word];
    for (unsigned i = 0; i < shot_limit; i++) impacts[i].active = 0;
    volatile uint16_t *palette = (volatile uint16_t *)0x05000200 + fx_bank*16 + first_ink;
    for (unsigned i = 0; i < sizeof colors / sizeof *colors; i++) {
        *palette++ = colors[i][0];
        *palette++ = colors[i][1];
    }
}

static unsigned trail_frame(const struct shot_effect *shot) {
    unsigned age = shot->age;
    switch (shot->style) {
    case power:  return power_frame + (age & 3);
    case ice:    return ice_frame + (age & 3);
    case wave:
        /* A vertical flip also mirrors the transverse axis of diagonal
           art. Half a World wave period restores its screen-space sign. */
        return wave_frame + ((age + (shot->dx && shot->dy < 0 ? 8 : 0)) & 15);
    case spazer: return spazer_frame + ((age >> 1) & 3);
    case plasma: return plasma_frame + ((age >> 1) & 3);
    default:
        /* At ages 13, 16, 19, 22 and 26 the World missile has advanced
           7, 11, 16, 22 and 32 pixels (01:51a1), measured along its axis. */
        if (age < 16) return missile_launch_frame;
        if (age < 19) return missile_launch_frame + 1;
        if (age < 22) return missile_launch_frame + 2;
        if (age < 26) return missile_launch_frame + 3;
        /* Keep flickering after the missile's own age saturates. */
        return missile_frame + ((rd(0xff97) >> 1) & 3);
    }
}

static void present_ice_impacts(unsigned visible) {
    /* Hold the full crystal long enough to read, then let its tips break away. */
    static const uint8_t phases[] = {0,0,1,1,2,2,3,3,3,3,3,3,4,4,5,5,6,6};
    volatile uint16_t *obj = (volatile uint16_t *)0x07000000 + 4*impact_obj;
    for (unsigned i = 0; i < shot_limit; i++, obj += 4) {
        struct ice_impact *hit = &impacts[i];
        unsigned age = (uint8_t)(rd(0xff97) - hit->born);
        if (!visible || age >= sizeof phases) hit->active = 0;
        obj[0] = 0x200;
        if (!hit->active) continue;
        int x = (int16_t)(hit->x-camera_word(0xffca)) + 120 + view_x_offset - 16;
        int y = (int16_t)(hit->y-camera_word(0xffc8)) + 80 + view_y_offset - 16;
        if (x <= -32 || x >= 240 || y <= -32 || y >= 160) continue;
        obj[0] = y & 255;
        obj[1] = (x & 511) | (2u << 14);
        obj[2] = (impact_tile + 16*phases[age]) | (fx_bank << 12);
    }
}

struct bounds { int left, top, right, bottom; };

static struct bounds player_bounds(volatile const uint16_t *oam) {
    struct bounds body = {240, 160, -64, -64};
    for (unsigned i = 0; i < 40; i++, oam += 4) {
        const uint8_t *obj = ram + 0x7e00 + 4*i;
        unsigned attr = obj[3], tile = obj[2];
        if (tile >= 0x7b || (attr & 15) == AIM_SHOT || (!obj[0] && !obj[1])) continue;
        if (oam[0] & 0x200) continue;
        int x = oam[1] & 511, y = oam[0] & 255;
        if (x >= 256) x -= 512;
        if (y >= 192) y -= 256;
        int right = x+8, bottom = y+((oam[0] & 0x8000) ? 16 : 8);
        if ((attr & 15) == WIDE_BODY && tile < 96) {
            if (attr & LEDGE_BODY_FLAG) {
                right = x+32; bottom = y+64;
            } else {
                const uint8_t *bounds = wide_aim_bounds(tile);
                right = x+bounds[2]; bottom = y+bounds[3];
                x += bounds[0]; y += bounds[1];
            }
        }
        if (body.left > x) body.left = x;
        if (body.top > y) body.top = y;
        if (body.right < right) body.right = right;
        if (body.bottom < bottom) body.bottom = bottom;
    }
    return body;
}

/* Punch the player's bounds plus one pixel of air out of the trail.
   Address the unflipped 4bpp tile rows, including partial edge tiles. */
static void clear_player_overlap(volatile uint32_t *tiles, struct bounds body,
                                 int x, int y, int flip_x, int flip_y) {
    int l = body.left-1-x, r = body.right+1-x;
    int t = body.top-1-y, b = body.bottom+1-y;
    if (flip_x) { int prev = l; l = 32-r; r = 32-prev; }
    if (flip_y) { int prev = t; t = 32-b; b = 32-prev; }
    if (l < 0) l = 0;
    if (t < 0) t = 0;
    if (r > 32) r = 32;
    if (b > 32) b = 32;
    if (l >= r || t >= b) return;
    for (int col = l/8; col <= (r-1)/8; col++) {
        unsigned mask = ~0u;
        if (col == l/8) mask <<= 4*(l&7);
        if (col == (r-1)/8) mask &= ~0u >> (4*(7-((r-1)&7)));
        for (int row = t; row < b; row++)
            tiles[(row/8)*32 + col*8 + (row&7)] &= ~mask;
    }
}

void wide_present_projectile_fx(unsigned objects_visible) {
    volatile uint16_t *oam = (volatile uint16_t *)0x07000000;
    unsigned written = 0;
    /* Fade and transition frames keep the original palette effects. */
    unsigned visible = objects_visible && rd(0xff9b) == 4 && !rd(0xd00e) && !rd(0xd063) && rd(0xff48) == 0x93;
    present_ice_impacts(visible);
    if (visible && shot_count) {
        struct bounds body = player_bounds(oam);
        for (unsigned i = 0; i < shot_count; i++) {
            const struct shot_effect *shot = &shots[i];
            unsigned offset = shot->offset;
            /* Match the four-byte OAM transfer before taking the projected
               coordinates and visibility from the actual native object. */
            if (oam_word(ram + 0x7e00 + offset) != shot->shadow) continue;
            volatile const uint16_t *source = oam + offset;
            unsigned y = source[0], x = source[1];
            if (y & 0x200) continue;
            int sx = (int)(x & 511), sy = (int)(y & 255);
            if (sx >= 256) sx -= 512;
            if (sy >= 192) sy -= 256;
            if (sx+4 >= body.left-1 && sx+4 <= body.right &&
                sy+4 >= body.top-1 && sy+4 <= body.bottom) continue;
            unsigned orientation = shot->dx ? (shot->dy ? 2 : 0) : 1;
            unsigned tile = first_tile + 16*written;
            unsigned frame = trail_frame(shot);
            const uint32_t *art = fx_tiles[frame][orientation];
            volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + tile*8;
            /* DMA3 is idle here, before the Queen's HBlank setup. */
            volatile uint32_t *dma = (volatile uint32_t *)0x040000d4;
            dma[0] = (uint32_t)art;
            dma[1] = (uint32_t)dst;
            dma[2] = 0x84000080;
            (void)dma[2];
            int anchor_x = fx_anchors[frame][orientation][0], anchor_y = fx_anchors[frame][orientation][1];
            /* The Power tile mirrors around 3.5, half a pixel before its anchor. */
            int mirror = shot->style == power ? 32 : 31;
            if (shot->dx < 0) anchor_x = mirror-anchor_x;
            if (shot->dy < 0) anchor_y = mirror-anchor_y;
            clear_player_overlap(dst, body, sx+4-anchor_x, sy+4-anchor_y,
                                 shot->dx < 0, shot->dy < 0);
            volatile uint16_t *entry = oam + 4*(first_obj+written++);
            entry[0] = (y+4-anchor_y) & 255;
            entry[1] = ((x+4-anchor_x) & 511) | (2u << 14) |
                       ((shot->dx < 0) << 12) | ((shot->dy < 0) << 13);
            entry[2] = tile | (2u << 10) | (fx_bank << 12);
        }
    }
    for (unsigned i = written; i < shot_limit; i++) oam[4*(first_obj+i)] = 0x200;
}
