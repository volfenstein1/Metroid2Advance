#include "logic.h"
#include <stdbool.h>

#define REG16(off) (*(volatile uint16_t *)(0x04000000u + (off)))
#define REG32(off) (*(volatile uint32_t *)(0x04000000u + (off)))
#define BG_PALETTE ((volatile uint16_t *)0x05000000)
#define OBJ_PALETTE ((volatile uint16_t *)0x05000200)
#define OAM ((volatile uint16_t *)0x07000000)
#define VIEW_X 40
#define VIEW_Y 8

/* A second, transparent copy of the background implements the DMG sprite
   priority bit: an object may sit behind all nonzero background pixels. */
static const uint16_t spread[16] = {
    0,0x1000,0x0100,0x1100,0x0010,0x1010,0x0110,0x1110,
    1,0x1001,0x0101,0x1101,0x0011,0x1011,0x0111,0x1111
};
static unsigned expand_planes(unsigned lo, unsigned hi) {
    unsigned pixels = spread[lo >> 4] | ((uint32_t)spread[lo & 15] << 16);
    return pixels | (spread[hi >> 4] << 1) | ((uint32_t)spread[hi & 15] << 17);
}

#ifdef REDUX_COLORS
#include "redux_video.h"
#define MASK_SOURCE(tile, row)
#define MASK_PIXELS(tile, row, mask) sprite_masked_row(tile, row, mask)
#else
#define MASK_SOURCE(tile, row) const uint8_t *src = ram + 16*(tile) + 2*(row)
#define MASK_PIXELS(tile, row, mask) expand_planes(src[0] & ~(mask), src[1] & ~(mask))
#endif


static unsigned update_tiles(void) {
    unsigned objects_changed = 0;
    for (unsigned group = 0; group < 12; group++) {
        unsigned dirty = dirty_tiles[group];
        if (!dirty) continue;
        dirty_tiles[group] = 0;
        if (group < 8) objects_changed = 1;
        for (unsigned i = group*32; dirty; i++, dirty >>= 1) {
            if (!(dirty & 1)) continue;
            const uint8_t *source = ram + i*16;
#ifdef REDUX_COLORS
            source = recolored_tile(i, source);
            const uint32_t *pose = i < 0x7b ? pose_display[i] : 0;
#endif
            volatile uint32_t *bg = (volatile uint32_t *)0x06000000 + i*8;
            for (unsigned row = 0; row < 8; row++, bg++) {
                unsigned pixels = expand_planes(source[0], source[1]);
                source += 2;
#ifdef WIDE_HUD
                /* Separate the original liquid flecks from their base color.
                   The two copies reassemble the live tile at room entry. */
                if (i==0x146) {
                    unsigned flecks=expand_planes(source[-2] & ~source[-1],0);
                    bg[(406-0x146)*8]=2*flecks;
                    bg[(407-0x146)*8]=pixels + 0x11111111 + 2*flecks;
                }
#endif
                bg[0] = pixels + 0x11111111;
                bg[0x4000/4] = pixels + ((pixels | pixels >> 1) & 0x11111111);
#ifdef REDUX_COLORS
                if (pose) bg[0x10000/4] = pose[row];
                else
#endif
                if (i < 256) bg[0x10000/4] = pixels;
            }
        }
    }
    return objects_changed;
}

/* Only sprites promoted above the transparent priority background need a
   software mask when the game changes a tile under them. */
struct masked_sprite { unsigned char index; uint16_t visible_rows, raster_rows; };
static struct masked_sprite background_sprites[40]
#ifdef REDUX_COLORS
    __attribute__((section(".ewram")))
#endif
    ;
static unsigned background_count;
static unsigned queen_raster_masks, queen_sprites_pending;

#ifdef REDUX_COLORS
#ifdef WIDE_HUD
#include "wide_gameplay.h"
#include "wide_hud.h"
#endif
#define BG_BANK(tile) bg_bank(tile)
#ifdef WIDE_HUD
#define OBJ_BANK(tile, attr) wide_obj_bank(tile, attr)
#else
#define OBJ_BANK(tile, attr) (((tile) < 0x7b && pose_display[tile] ? pose_bank[tile] : obj_banks[tile]) | (((attr) & 0x10) << 11))
#endif
#else
#define BG_BANK(tile) 0u
#define OBJ_BANK(tile, attr) (((attr) & 0x10) << 8)
#endif

static void set_map_entry(unsigned index, uint8_t tile) {
    unsigned entry = tile;
    if (!(ram[0x7f40] & 16) && tile < 128) entry += 256;
    entry |= BG_BANK(tile);
    ((volatile uint16_t *)0x0600e000)[index] = entry;
#ifdef WIDE_HUD
    room_tile_changed(index, entry);
#endif
}

/* No objects can overlap the map while the reboot loader has the LCD off. */
void fill_boot_map(unsigned index, unsigned count, unsigned tile) {
    unsigned entry = tile + ((!(ram[0x7f40] & 16) && tile < 128) ? 256 : 0);
    volatile uint16_t *dst = (volatile uint16_t *)0x0600e000 + index;
    for (unsigned i = 0; i < count; i++) dst[i] = entry | BG_BANK(tile);
}

void copy_boot_map(unsigned index, const uint8_t *src, unsigned count) {
    volatile uint16_t *map = (volatile uint16_t *)0x0600e000+index;
    uint8_t *mirror = ram+0x1800+index;
    unsigned signed_tiles = !(ram[0x7f40] & 16);
    for (unsigned i = 0; i < count; i++) {
        unsigned tile = src[i];
        mirror[i] = tile;
        map[i] = (tile + ((signed_tiles && tile < 128) ? 256 : 0)) | BG_BANK(tile);
    }
}

/* During reboot the cartridge zeros VRAM. Fill the three native copies of
   each complete tile, leaving partial edge tiles for the ordinary converter. */
static void fill_video_words(unsigned dest, unsigned count, uint32_t value) {
    REG32(0xd4) = (unsigned)&value;
    REG32(0xd8) = dest;
    REG32(0xdc) = 0x85000000 | count;
    (void)REG32(0xdc);
}

void clear_boot_tiles(unsigned low, unsigned high) {
    unsigned first = (low-0x8000+15)/16, end = (high+1-0x8000)/16;
    if (first < end) {
#ifdef REDUX_COLORS
        for (unsigned i = first; i < end && i < 0x7b; i++) {
            pose_display[i] = 0;
        }
#endif
        unsigned words = (end-first)*8;
        fill_video_words(0x06000000+first*32, words, 0x11111111);
        fill_video_words(0x06004000+first*32, words, 0);
        if (first < 256) fill_video_words(0x06010000+first*32,
                                         ((end < 256 ? end : 256)-first)*8, 0);
    }
    if (low & 15) {
        unsigned tile = (low-0x8000)/16;
        dirty_tiles[tile>>5] |= 1u << (tile&31);
    }
    if ((high & 15) != 15) dirty_tiles[end>>5] |= 1u << (end&31);
}

/* The reboot disables BG and OBJ in the middle of the Game Over frame. */
void mask_reboot_screen(unsigned line) {
    if (line < 144) REG16(0x46) = (VIEW_Y << 8) | (VIEW_Y+line+1);
}

/* Individual map writes reach VRAM immediately. Switching LCDC tile addressing
   reinterprets every existing entry in both 32 x 32 maps. */
static void update_maps(unsigned lcd) {
    static unsigned tile_mode;
    if ((lcd & 16) == tile_mode) return;
    tile_mode = lcd & 16;
    for (unsigned index = 0; index < 2048; index++)
        set_map_entry(index, ram[0x1800 + index]);
}

/* Sampled only by the original STAT polling service; keep the per-line table
   in EWRAM so the renderer's deadline-sensitive code fits internal RAM. */
uint8_t sprite_fetch_ticks[144] __attribute__((section(".ewram")));

/* For overlapping objects of different BG priorities, use one GBA OBJ
   priority and mask the behind-BG object against the original tile colors.
   This keeps OAM ordering wherever both objects contribute a pixel. */
static unsigned masked_objects;

/* A DMA begun before line zero can still be writing sprite attributes
   during the first two visible lines. Save the ten entries the display
   can see on each affected line before replacing the OAM shadow. */
struct sprite { uint8_t y, x, tile, attr; };
static struct sprite dma_sprites[2][10] __attribute__((section(".ewram")));
static unsigned dma_count[2], dma_lines, extra_objects;
static bool dma_cleanup_pending, sprite_vblank_active;

static int covers_line(unsigned y, unsigned line, unsigned height) {
    return line + 16 >= y && line + 16 < y + height;
}

static uint32_t sprite_word(const uint8_t *bytes) {
    /* Each entry in the two OAM buffers is word-aligned. */
    uint32_t word;
    __builtin_memcpy(&word, __builtin_assume_aligned(bytes, 4), sizeof(word));
    return word;
}

static void capture_dma_line(unsigned line, unsigned first_tick, unsigned lcd) {
    const uint8_t *old = ram + 0x7e00, *next = ram + 0x4000;
    unsigned height = lcd & 4 ? 16 : 8;
    unsigned start = 4560 + 456*line;
    unsigned draw = start + 252 + (rd(0xff43) & 7) + 2;
    unsigned last_tick = first_tick + 4*159;
    if (draw >= last_tick) return;

    unsigned count = 0;
    for (unsigned i = 0; i < 160 && count < 10; i += 4) {
        unsigned y = first_tick + 4*i <= start+80 ? next[i] : old[i];
        count += covers_line(y, line, height);
    }
    /* Sample the OAM bus on the half machine-cycle at the end of mode 3.
       When DMA and rendering coincide, the line still sees the old byte. */
    draw += 6*count;
    if (draw >= last_tick) return;
    unsigned copied = draw < first_tick ? 0 : (draw-first_tick)/4+1;
    unsigned complete = copied & ~3u;
    unsigned partial_mask = (1u << (8*(copied & 3))) - 1;
    unsigned changed = 0;
    count = 0;
    for (unsigned i = 0; i < 160; i += 4) {
        union { uint32_t word; struct sprite obj; } visible;
        uint32_t replacement = sprite_word(next+i);
        if (i < complete) {
            visible.word = replacement;
        } else {
            visible.word = sprite_word(old+i);
            if (i == complete)
                visible.word = (visible.word & ~partial_mask) | (replacement & partial_mask);
        }
        int shown = covers_line(visible.obj.y, line, height);
        if (shown && count < 10) dma_sprites[line][count++] = visible.obj;
        if (i >= complete && (shown || covers_line(replacement & 255, line, height)))
            changed |= visible.word ^ replacement;
    }
    dma_count[line] = count;
    if (changed) dma_lines |= 1u << line;
}

static unsigned flip_bits(unsigned bits) {
    static const uint8_t reverse[16] = {0,8,4,12,2,10,6,14,1,9,5,13,3,11,7,15};
    return (reverse[bits & 15] << 4) | reverse[bits >> 4];
}

static unsigned opaque_tile_row(unsigned map, unsigned x, unsigned y, unsigned lcd) {
    unsigned index = ram[map + 32*((y >> 3) & 31) + ((x >> 3) & 31)];
    if (!(lcd & 16) && index < 128) index += 256;
    const uint8_t *row = ram + 16*index + 2*(y & 7);
    return row[0] | row[1];
}

static unsigned map_mask(unsigned map, unsigned x, unsigned y, unsigned lcd) {
#ifdef WIDE_HUD
    if (displayed_scenery && map==(lcd & 8 ? 0x1c00 : 0x1800)) {
        unsigned i=((y&248)<<2)+((x&255)>>3);
        unsigned a=room_front[i]&511, b=room_front[(i&~31)|((i+1)&31)]&511;
        const uint8_t *row=ram+2*(y&7);
        unsigned first=a==400 ? 0 : row[16*a] | row[16*a+1];
        unsigned next=b==400 ? 0 : row[16*b] | row[16*b+1];
        return ((first<<8 | next)>>(8-(x&7)))&255;
    }
#endif
    unsigned bits = opaque_tile_row(map, x, y, lcd);
    if (!(x & 7)) return bits;
    return ((bits << 8 | opaque_tile_row(map, x+8, y, lcd)) >> (8-(x & 7))) & 255;
}

static unsigned background_mask(int x, int y, unsigned lcd) {
    if (!(lcd & 1)) return 0;
    int wx = (int)rd(0xff4b)-7, wy = rd(0xff4a);
#ifdef WIDE_HUD
    /* Map coordinates follow the room. The cartridge message window stays
       at its fixed position on the display. */
    wx -= view_x_offset;
#endif
    unsigned bg_map = lcd & 8 ? 0x1c00 : 0x1800;
    if (!(lcd & 32) || y < wy || x+8 <= wx)
        return map_mask(bg_map, x+rd(0xff43), y+rd(0xff42), lcd);
    unsigned window = map_mask(lcd & 64 ? 0x1c00 : 0x1800, x-wx, y-wy, lcd);
    if (x >= wx) return window;
    unsigned bg = map_mask(bg_map, x+rd(0xff43), y+rd(0xff42), lcd);
    unsigned split = 255u >> (wx-x);
    return (bg & ~split) | (window & split);
}

/* Map writes and the display run concurrently. Refresh the affected OBJ rows
   at the tile write so the display sees the same change on this scanline. */
static void refresh_tile_overlap(int x, int y, unsigned lcd) {
    unsigned height = lcd & 4 ? 16 : 8;
    for (unsigned j = 0; j < background_count; j++) {
        unsigned i = background_sprites[j].index;
        const uint8_t *obj = ram + 0x7e00 + 4*i;
        int left = (int)obj[1]-8, top = (int)obj[0]-16;
#ifdef WIDE_HUD
        if (displayed_scenery) left = wide_sprite_x(obj[1])-VIEW_X-view_x_offset;
#endif
        if (x >= left+8 || x+8 <= left || y >= top+(int)height || y+8 <= top) continue;
        unsigned tile = height == 16 ? obj[2] & ~1u : obj[2];
        volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + 8*(256+2*i);
        for (int line = y < top ? top : y; line < y+8 && line < top+(int)height; line++) {
            unsigned row = line-top;
            if (!(background_sprites[j].visible_rows & (1u << row))) continue;
            unsigned mask = background_mask(left, line, lcd);
            if (obj[3] & 0x20) mask = flip_bits(mask);
            if (obj[3] & 0x40) row = height-1-row;
            MASK_SOURCE(tile, row);
            dst[row] = MASK_PIXELS(tile, row, mask);
        }
    }
}

/* The block routines replace four BG entries in HBlank. If the GBA display
   is still above a row the DMG has drawn, let it finish those old pixels.
   Once the bottom of the block has passed, later lines can run freely. */
void sync_block_display(unsigned address) {
    unsigned lcd = rd(0xff40);
    if (!(lcd & 128) || ((address >> 10) & 1) != ((lcd >> 3) & 1)) return;
    int x = (((address & 31)*8 - rd(0xff43) + 15) & 255) - 15;
    int y = ((((address >> 5) & 31)*8 - rd(0xff42) + 15) & 255) - 15;
    if (x >= 160 || y >= 144) return;
    int line = (int)display_line();
    if (line >= 144 || line < y) return;
    int next = line+1 < y+16 ? line+1 : y+16;
    if (next <= 0) return;
    unsigned last = VIEW_Y + next - 1;
    for (;;) {
        unsigned scan = REG16(6);
        if (scan < 160 && (scan > last || (scan == last && (REG16(4) & 2)))) break;
    }
}

/* Prepare the four entries before waiting for HBlank so the bottom pair
   reaches VRAM before the next GBA scanline fetches its first tile. */
void write_block_display(unsigned address, unsigned first, unsigned increment) {
    unsigned mode = rd(0xff40) & 16;
    uint16_t entries[4];
    for (unsigned i = 0; i < 4; i++) {
        unsigned tile = (first + i*increment) & 255;
        entries[i] = (tile + ((!mode && tile < 128) ? 256 : 0)) | BG_BANK(tile);
    }
    volatile uint16_t *map = (volatile uint16_t *)0x0600e000 + address - 0x9800;
    sync_block_display(address);
    map[0] = entries[0]; map[1] = entries[1];
    map[32] = entries[2]; map[33] = entries[3];
#ifdef WIDE_HUD
    for (unsigned j=0; j<4; j++)
        room_tile_changed(address-0x9800+(j&1)+(j>>1)*32, entries[j]);
#endif
}

void write_map_tile(unsigned index, uint8_t tile) {
    set_map_entry(index, tile);
    if (!background_count) return;
    unsigned lcd = rd(0xff40), map = index >> 10;
    int x = (index & 31)*8, y = ((index >> 5) & 31)*8;
    if (map == ((lcd >> 3) & 1)) {
        int left = ((x-rd(0xff43)+7) & 255)-7;
        int top = ((y-rd(0xff42)+7) & 255)-7;
        if (left < 160 && top < 144) refresh_tile_overlap(left, top, lcd);
    }
    if ((lcd & 32) && map == ((lcd >> 6) & 1)) {
        int left = x+rd(0xff4b)-7;
#ifdef WIDE_HUD
        left -= view_x_offset;
#endif
        refresh_tile_overlap(left, y+rd(0xff4a), lcd);
    }
}

#ifdef WIDE_HUD
/* Most of Samus's tiles at the landing site sit entirely over exposed sky.
   Keep the scratch copy so a later map write can still mask individual rows. */
static __attribute__((noinline)) int copy_uncovered_pose(volatile uint32_t *dst,
        unsigned tile, int left, int top, unsigned lcd) {
    if (queen_raster_masks || active_colors == set_Credits || tile >= 0x7b || !pose_display[tile]) return 0;
    if ((lcd & 32) && left+8+view_x_offset > (int)rd(0xff4b)-7 && top+8 > (int)rd(0xff4a)) return 0;
    unsigned x = left + rd(0xff43), y = top + rd(0xff42);
    unsigned col = (x & 255) >> 3, end = ((x+7) & 255) >> 3;
    unsigned row = (y & 248) << 2, bottom = ((y+7) & 248) << 2;
    if (room_front[row+col] != 400 || room_front[row+end] != 400 ||
        room_front[bottom+col] != 400 || room_front[bottom+end] != 400) return 0;
    const uint32_t *src = pose_display[tile];
    for (unsigned r = 0; r < 8; r++) dst[r] = src[r];
    return 1;
}
#endif

static void mask_sprites(unsigned height, unsigned overflow, unsigned mixed, unsigned lcd, const uint8_t *oam) {
    uint8_t used[144];
    uint8_t promoted[40];
    int head_left = (int)rd(0xff4b)-7;
    unsigned head_top = rd(0xff4a), head_end = rd(0xc3ac)+1;
    if (head_end > 136) head_end = 136;
    /* Scan back to front and retain only candidates that can promote an
       earlier object. This is the same transitive overlap test without
       rescanning offscreen-X or unpromoted behind-BG entries. */
    uint16_t foreground[40];
    unsigned foreground_count = 0;
    for (int i = 39; i >= 0; i--) {
        const uint8_t *obj = oam + 4*i;
        unsigned x = obj[1], y = obj[0];
        promoted[i] = 0;
#ifdef WIDE_HUD
        if (wide_custom_sprite(obj)) continue;
        if (displayed_scenery && (obj[3]&0x80)) {
            promoted[i]=1;
            continue;
        }
#endif
        if (!mixed || !x || x >= 168) continue;
        if (obj[3] & 0x80) {
            if (!y || y >= 160) continue;
            for (unsigned j = 0; j < foreground_count; j++) {
                int dx = (int)(foreground[j] >> 8)-(int)x;
                int dy = (int)(foreground[j] & 255)-(int)y;
                if (dx > -8 && dx < 8 && dy > -(int)height && dy < (int)height) {
                    promoted[i] = 1;
                    break;
                }
            }
            if (!promoted[i]) continue;
        }
        foreground[foreground_count++] = y | x << 8;
    }
    if (overflow) for (unsigned line = 0; line < 144; line++) used[line] = 0;
    for (unsigned i = 0; i < 40; i++) {
        const uint8_t *obj = oam + 4*i;
#ifdef WIDE_HUD
        if (wide_custom_sprite(obj)) continue;
#endif
        int top = (int)obj[0] - 16;
#ifdef WIDE_HUD
        int left = (int)obj[1]-8;
        unsigned visible=obj[1] && obj[1]<168 && top<144 && top+(int)height>0;
        if (displayed_scenery) {
            int screen_x=wide_sprite_x(obj[1]);
            left=screen_x-VIEW_X-view_x_offset;
            top=(int8_t)(obj[0]-80)+64;
            visible=screen_x>-8 && screen_x<240 &&
                    top+VIEW_Y+view_y_offset>-(int)height && top+VIEW_Y+view_y_offset<160;
        }
        if ((top >= 144 || top+(int)height <= 0) && (!visible || !promoted[i])) continue;
#else
        if (top >= 144 || top + (int)height <= 0) continue;
#endif
        unsigned hidden = 0;
        if (overflow
#ifdef WIDE_HUD
            && top+(int)height>0
#endif
        ) {
            /* The first ten entries claim the DMG line, even with X offscreen. */
            unsigned first = top < 0 ? 0 : top;
            unsigned end = top+(int)height > 144 ? 144 : top+(int)height;
            for (unsigned line = first; line < end; line++)
                if (++used[line] > 10) hidden |= 1u << (line-top);
        }
        for (int line = 0; dma_lines >> line; line++)
            if ((dma_lines & (1u << line)) && line >= top && line < top+(int)height)
                hidden |= 1u << (line-top);
        unsigned x = obj[1], attr = obj[3], promote = promoted[i];
#ifdef WIDE_HUD
        if (!visible || (!hidden && !promote)) continue;
#else
        if (!x || x >= 168 || (!hidden && !promote)) continue;
#endif
        unsigned slot = background_count;
        if (promote)
            background_sprites[background_count++] = (struct masked_sprite){i, ((1u << height) - 1) & ~hidden, 0};

        unsigned tile = height == 16 ? obj[2] & ~1u : obj[2];
        unsigned scratch = 256 + 2*i;
        volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + 8*scratch;
        unsigned rows = height;
#ifdef WIDE_HUD
        if (promote && displayed_scenery && height == 8 && !hidden &&
            copy_uncovered_pose(dst, tile, left, top, lcd)) rows = 0;
#endif
        for (unsigned row = 0; row < rows; row++) {
            unsigned source_row = attr & 0x40 ? height-1-row : row;
            if (hidden & (1u << row)) {
                dst[source_row] = 0;
                continue;
            }
            /* VBlank fixes the entire head window for this frame. Its rows
               need no later scroll value and can be masked before gameplay. */
            if (promote && queen_raster_masks &&
                !((lcd & 32) && (int)x-8 >= head_left &&
                  top+(int)row >= (int)head_top && top+(int)row < (int)head_end)) {
                background_sprites[slot].raster_rows |= 1u << row;
                continue;
            }
#ifdef WIDE_HUD
            unsigned mask = promote ? background_mask(left, top+(int)row, lcd) : 0;
#else
            unsigned mask = promote ? background_mask((int)x-8, top+(int)row, lcd) : 0;
#endif
            if (mask && (attr & 0x20)) mask = flip_bits(mask);
            MASK_SOURCE(tile, source_row);
            dst[source_row] = MASK_PIXELS(tile, source_row, mask);
        }
        volatile uint16_t *entry = OAM + 4*i;
        unsigned attributes = OBJ_BANK(tile, attr);
        if (!promote && (attr & 0x80)) attributes |= 2u << 10;
        entry[2] = attributes | scratch;
        masked_objects = 1;
    }
}

static void draw_dma_lines(unsigned height, unsigned lcd) {
    unsigned written = 0;
    for (unsigned line = 0; line < 2; line++) {
        if (!(lcd & 2) || !(dma_lines & (1u << line))) continue;
        for (unsigned i = 0; i < dma_count[line]; i++) {
            struct sprite s = dma_sprites[line][i];
            if (!s.x || s.x >= 168) continue;
            unsigned row = line + 16 - s.y;
            if (s.attr & 0x40) row = height-1-row;
            unsigned tile = height == 16 ? s.tile & ~1u : s.tile;
            MASK_SOURCE(tile, row);
            unsigned mask = s.attr & 0x80 ? background_mask((int)s.x-8, line, lcd) : 0;
            if (s.attr & 0x20) mask = flip_bits(mask);
            unsigned scratch = 336 + written;
            volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + 8*scratch;
            dst[0] = MASK_PIXELS(tile, row, mask);
            for (unsigned row = 1; row < 8; row++) dst[row] = 0;
            volatile uint16_t *entry = OAM + 4*(40+written++);
#ifdef WIDE_HUD
            entry[0] = (VIEW_Y + line + view_y_offset) & 255;
#else
            entry[0] = VIEW_Y + line;
#endif
#ifdef WIDE_HUD
            entry[1] = ((VIEW_X + s.x - 8 + view_x_offset) & 511) | ((s.attr & 0x20) << 7);
#else
            entry[1] = VIEW_X + s.x - 8 + ((s.attr & 0x20) << 7);
#endif
            entry[2] = scratch | OBJ_BANK(s.tile, s.attr);
        }
    }
    for (unsigned i = written; i < extra_objects; i++) OAM[4*(40+i)] = 0x200;
    extra_objects = written;
}

#ifdef WIDE_HUD
/* Keep the wide sprite pass within the linker's fast IWRAM region. */
__attribute__((minsize))
#endif
static void update_sprites(void) {
#ifdef WIDE_HUD
    /* Map drawing can span multiple scanouts. Keep the last gameplay OAM
       visible until the complete map replaces it, including its camera offset. */
    if (rd(0xff9b)==8) {
        queen_sprites_pending=1;
        return;
    }
#endif
    /* OAM is immutable during this update. Cache its words on the fast
       stack for the repeated overlap and scanline-limit passes. */
    uint32_t object_words[40];
    for (unsigned i = 0; i < 40; i++) object_words[i] = sprite_word(ram + 0x7e00 + 4*i);
    const uint8_t *oam = (const uint8_t *)object_words;
    int8_t boundaries[145];
    for (unsigned i = 0; i < 145; i++) boundaries[i] = 0;
    unsigned lcd = rd(0xff40);
    const unsigned height16 = (lcd & 4) != 0;
#ifdef WIDE_HUD
    unsigned wide_objects = shows_wide_objects();
#endif
    unsigned behind = 0, mixed_priority = 0;
    for (unsigned i = 0; i < 40; i++) {
        const uint8_t *obj = oam + 4*i;
        unsigned y = obj[0], x = obj[1];
        int top = (int)y - 16, bottom = top + (height16 ? 16 : 8);
        if (top < 144 && bottom > 0) {
            boundaries[top < 0 ? 0 : top]++;
            boundaries[bottom > 144 ? 144 : bottom]--;
        }
        volatile uint16_t *entry = OAM + 4*i;
#ifdef WIDE_HUD
        if (wide_custom_sprite(obj)) {
            if (lcd & 2) show_wide_sprite(entry, obj, obj_banks[obj[2]], view_y_offset);
            else entry[0] = 0x200;
            continue;
        }
        if ((obj[2] == 0x9a || obj[2] == 0x9b) && hud_playing() &&
            (y == 0x90 || y == 0x98) && (x == 0x80 || x == 0x88)) {
            entry[0] = 0x200;
            continue;
        }
#endif
#ifdef WIDE_HUD
        int screen_x = (int)x - 8 + VIEW_X + view_x_offset;
        unsigned visible = x && x < 168 && y && y < 160;
        if (wide_objects) {
            screen_x = wide_sprite_x(x);
            int screen_y = (int)(int8_t)(y - 80) + 72 + view_y_offset;
            visible = screen_x > -8 && screen_x < 240 &&
                      screen_y > -(height16 ? 16 : 8) && screen_y < 160 &&
                      (x || y || obj[2] || obj[3]);
        }
        if (!visible || !(lcd & 2)) {
#else
        if (!x || x >= 168 || !y || y >= 160 || !(lcd & 2)) {
#endif
            entry[0] = 0x200;
            continue;
        }
        unsigned tile = obj[2], attr = obj[3];
        if (attr & 0x80) behind = 1;
        else mixed_priority |= behind;
#ifdef WIDE_HUD
        y+=view_y_offset;
#endif
        entry[0] = ((y-16+VIEW_Y) & 255) | (height16 << 15);
#ifdef WIDE_HUD
        entry[1] = (screen_x & 511) | (attr & 0x60) << 7;
#else
        entry[1] = ((x-8+VIEW_X) & 511) | (attr & 0x60) << 7;
#endif
        entry[2] = (tile & ~height16) | OBJ_BANK(tile, attr) | (attr & 0x80) << 4;
    }
    int active = 0;
    unsigned overflow = 0;
    for (unsigned line = 0; line < 144; line++) {
        active += boundaries[line];
        if (active > 10) overflow = 1;
        sprite_fetch_ticks[line] = 6 * (active > 10 ? 10 : active);
    }
    masked_objects = background_count = 0;
    if ((overflow || mixed_priority || dma_lines
#ifdef WIDE_HUD
         || (behind && displayed_scenery)
#endif
        ) && (lcd & 2))
        mask_sprites(height16 ? 16 : 8, overflow, mixed_priority, lcd, oam);
    if (dma_lines || extra_objects) draw_dma_lines(height16 ? 16 : 8, lcd);
}

void begin_sprite_frame(void) {
    sprite_vblank_active = true;
    /* Expire the old line overlays. If this VBlank transfers new OAM,
       that rebuild will replace them before the frame is presented. */
    dma_cleanup_pending = dma_lines != 0;
    dma_lines = 0;
}

void finish_sprite_frame(void) {
    sprite_vblank_active = false;
    if (dma_cleanup_pending) {
        dma_cleanup_pending = false;
        update_sprites();
    }
}

void transfer_sprites(void) {
    dma_cleanup_pending = false;
    dma_lines = 0;
    /* LD A,$C0 and LDH [rDMA],A take 20 clocks. The first OAM byte
       arrives eight clocks later, then one byte arrives every four. */
    unsigned first_tick = dmg_ticks + 28;
    unsigned lcd = rd(0xff40);
    if ((lcd & 0x82) == 0x82 && dmg_ticks < 4560 && first_tick+4*159 >= 4560+252) {
        capture_dma_line(0, first_tick, lcd);
        capture_dma_line(1, first_tick, lcd);
    }
    for (unsigned i = 0; i < 160; i += 4) {
        uint32_t word = sprite_word(ram + 0x4000 + i);
        __builtin_memcpy(__builtin_assume_aligned(ram + 0x7e00 + i, 4), &word, sizeof(word));
    }
    /* The Queen's VBlank writes her scroll and head window after OAM DMA.
       Build priority masks only once those values and new tiles are ready. */
    if (sprite_vblank_active && rd(0xd08b) == 0x11 && dmg_ticks < 4560)
        queen_sprites_pending = 1;
    else { queen_raster_masks = 0; update_sprites(); }
}

static void palette(volatile uint16_t *dest, unsigned packed) {
#ifdef REDUX_COLORS
#ifdef WIDE_HUD
    /* The Queen toggles her body scanlines between $93 and $03 on a hit. */
    if (packed==3 && active_colors==set_queen && rd(0xc3d2)==3) {
        for (unsigned i=0;i<4;i++) dest[i]=queen_body_flash[i];
        return;
    }
#endif
    redux_palette(dest, packed, 0);
#else
    static const uint16_t shades[] = {0x7fff, 0x56b5, 0x294a, 0};
    for (unsigned i = 0; i < 4; i++, packed >>= 2) dest[i] = shades[packed & 3];
#endif
}

/* HBlank DMA applies the Queen's original scanline changes to both copies of
   the background, the head window, and the four DMG background shades. */
static uint32_t raster_scroll[161] __attribute__((section(".ewram"), aligned(4)));
static uint32_t raster_palette[161][2] __attribute__((section(".ewram"), aligned(4)));
static uint16_t raster_control[162] __attribute__((section(".ewram"), aligned(4)));
static unsigned raster_active, raster_control_valid, raster_head_end, raster_hud_prepared;

/* Promoted sprites retain OAM order against foreground objects, but their
   mask must use the scroll/window for each raster segment, not the prior HUD.
   Each visible row is generated once, before its segment reaches the display. */
static __attribute__((noinline)) void update_queen_masks(unsigned first, unsigned end) {
    if (!queen_raster_masks) return;
    if (end > 144) end = 144;
    unsigned lcd = rd(0xff40), height = lcd & 4 ? 16 : 8;
    for (unsigned j = 0; j < background_count; j++) {
        unsigned pending = background_sprites[j].raster_rows;
        if (!pending) continue;
        unsigned i = background_sprites[j].index;
        const uint8_t *obj = ram + 0x7e00 + 4*i;
        int top = (int)obj[0]-16;
        unsigned tile = height == 16 ? obj[2] & ~1u : obj[2];
        volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + 8*(256+2*i);
        int start = top > (int)first ? top : (int)first;
        for (int line = start; line < (int)end && line < top+(int)height; line++) {
            unsigned row = line-top, bit = 1u << row;
            if (!(pending & bit)) continue;
            pending &= ~bit;
            unsigned mask = background_mask((int)obj[1]-8, line, lcd);
            if (obj[3] & 0x20) mask = flip_bits(mask);
            if (obj[3] & 0x40) row = height-1-row;
            MASK_SOURCE(tile, row);
            dst[row] = MASK_PIXELS(tile, row, mask);
        }
        background_sprites[j].raster_rows = pending;
    }
}

/* Prepare promoted sprite rows without consuming their pending flags:
   a later source write can still change an upcoming display-list segment. */
static void prepare_queen_segment_masks(unsigned first, unsigned end, unsigned lcd, unsigned scroll) {
    if (!queen_raster_masks) return;
    unsigned height = lcd & 4 ? 16 : 8;
    int wx = (int)rd(0xff4b)-7, wy = rd(0xff4a);
    for (unsigned j = 0; j < background_count; j++) {
        unsigned pending = background_sprites[j].raster_rows;
        if (!pending) continue;
        const uint8_t *obj = ram+0x7e00+4*background_sprites[j].index;
        int top = (int)obj[0]-16, x = (int)obj[1]-8;
        unsigned tile = height == 16 ? obj[2] & ~1u : obj[2];
        volatile uint32_t *dst = (volatile uint32_t *)0x06010000 +
            8*(256+2*background_sprites[j].index);
        int start = top > (int)first ? top : (int)first;
        for (int line = start; line < (int)end && line < top+(int)height; line++) {
            unsigned row = line-top;
            if (!(pending & (1u << row))) continue;
            unsigned mask = 0;
            if (lcd & 1) {
                unsigned bg = lcd & 8 ? 0x1c00 : 0x1800;
                if ((lcd & 32) && line >= wy && x+8 > wx) {
                    mask = map_mask(lcd & 64 ? 0x1c00 : 0x1800, x-wx, line-wy, lcd);
                    if (x < wx) {
                        unsigned split = 255u >> (wx-x);
                        mask = (mask & split) | (map_mask(bg, x+scroll,
                            line+rd(0xff42), lcd) & ~split);
                    }
                } else mask = map_mask(bg, x+scroll, line+rd(0xff42), lcd);
            }
            if (obj[3] & 0x20) mask = flip_bits(mask);
            if (obj[3] & 0x40) row = height-1-row;
            MASK_SOURCE(tile, row);
            dst[row] = MASK_PIXELS(tile, row, mask);
        }
    }
}

/* Stage the pending display list. Tokens1/2 capture body/room scroll;
   token3 closes the window while retaining the preceding scroll and palette.
   Starting from the current registers preserves already-consumed captures. */
void prepare_queen_raster(void) {
    unsigned lcd = rd(0xff40);
    if (!raster_active || !(lcd & 128) || !(rd(0xffff) & 2) || !(rd(0xff41) & 0x40)) return;
    unsigned p = rd(0xc3aa) | rd(0xc3ab) << 8;
    unsigned line = rd(0xff45)+1, scroll = rd(0xff43), color = rd(0xff47);
    for (unsigned n = 0; n < 8 && line < 144; n++, p += 2) {
        unsigned token = rd(p), kind = token & 127;
        if (token == 255 || kind == 4) return;
        if (kind == 1) {
            scroll = rd(0xc3a1);
            if (rd(0xc3d2)) color = rd(0xc3d2);
        }
        if (kind == 2) { scroll = rd(0xc206); color = 0x93; }
        if (kind == 3) lcd &= ~32u;
        if (token & 128) continue;
        unsigned end = rd(p+1)+1;
        if (end <= line || end > 144) end = 144;
        uint32_t bg = (uint16_t)(scroll-VIEW_X) |
            (uint32_t)(uint16_t)(rd(0xff42)-VIEW_Y) << 16;
        uint16_t colors[4];
        palette(colors, color);
        uint32_t first = colors[0] | (uint32_t)colors[1] << 16;
        uint32_t second = colors[2] | (uint32_t)colors[3] << 16;
        for (unsigned y = line+VIEW_Y; y < end+VIEW_Y; y++) {
            raster_scroll[y] = bg;
            raster_palette[y][0] = first;
            raster_palette[y][1] = second;
        }
        prepare_queen_segment_masks(line, end, lcd, scroll);
        line = end;
    }
}

/* Called before the last STAT interrupt; those final rows have fixed scroll. */
static __attribute__((noinline)) void prepare_queen_hud(
        uint32_t first, uint32_t second) {
    uint32_t hud = (uint16_t)(0-VIEW_X) |
        (uint32_t)(uint16_t)(0x70-VIEW_Y) << 16;
    for (unsigned y = 136+VIEW_Y; y <= 160; y++) {
        raster_scroll[y] = hud;
        raster_palette[y][0] = first;
        raster_palette[y][1] = second;
    }
}

__attribute__((minsize)) void update_raster_line(unsigned line) {
    if (!raster_active) return;
    unsigned stat = (rd(0xffff) & 2) && (rd(0xff41) & 0x40);
    if (stat && line == 136 && raster_hud_prepared) {
        update_queen_masks(136, 144);
        return; /* final token's fixed HUD was prepared by the preceding event */
    }
    uint32_t bg = (uint16_t)(rd(0xff43)-VIEW_X) |
        (uint32_t)(uint16_t)(rd(0xff42)-VIEW_Y) << 16;
    uint16_t colors[4];
    palette(colors, rd(0xff47));
    uint32_t first = colors[0] | (uint32_t)colors[1] << 16;
    uint32_t second = colors[2] | (uint32_t)colors[3] << 16;
    unsigned next = rd(0xff45)+1;
    unsigned end = next > line && next < 144 && stat ? next+VIEW_Y : 161;
    for (unsigned y = line ? line+VIEW_Y : 0; y < end; y++) {
        raster_scroll[y] = bg;
        raster_palette[y][0] = first;
        raster_palette[y][1] = second;
    }
    /* The final token changes only scroll and window enable. Prepare its
       constant HUD when the preceding interrupt schedules line135. */
    if (stat && next == 136 && line < 136 &&
        rd(rd(0xc3aa) | rd(0xc3ab) << 8) == 4) {
        prepare_queen_hud(first, second);
        raster_hud_prepared = 1;
    }
    update_queen_masks(line, end > VIEW_Y ? end-VIEW_Y : 0);
}

static __attribute__((noinline)) void begin_raster(void) {
    raster_hud_prepared = 0;
    raster_active = rd(0xd08b) == 0x11 && (rd(0xff40) & 128);
    if (!raster_active) { raster_control_valid = 0; return; }
    /* The head cutoff is fixed by VBlank's list. Update only the rows whose
       enable bit changed; later STAT execution must not miss this deadline. */
    unsigned end = 0;
    if ((rd(0xff40) & 32) && rd(0xff4b) < 167 && rd(0xff4a) < 144) {
        end = rd(0xc3ac)+1;
        if (end > 136) end = 136;
        end = (rd(0xffff) & 2) && (rd(0xff41) & 0x40) ? end+VIEW_Y : 161;
    }
    unsigned first = !raster_control_valid ? 0 : end < raster_head_end ? end : raster_head_end;
    unsigned last = !raster_control_valid ? 161 : end > raster_head_end ? end : raster_head_end;
    for (unsigned y = first; y < last; y++) raster_control[y] = 0x5f40 | (y < end ? 0x2000 : 0);
    raster_head_end = end;
    raster_control_valid = 1;
    update_raster_line(0);
    /* Increment source; reload destination after each repeated HBlank burst. */
    /* Head WX/WY are fixed by VBlank; only the two background scroll pairs
       need DMA. Sharing their source removes redundant head-table writes. */
    REG32(0xb0) = (uint32_t)(raster_scroll+1);
    REG32(0xb4) = 0x04000010;
    REG32(0xb8) = 0xa2600002;
    REG32(0xbc) = (uint32_t)(raster_scroll+1);
    REG32(0xc0) = 0x04000018;
    REG32(0xc4) = 0xa2600002;
    REG32(0xc8) = (uint32_t)(raster_palette+1);
    REG32(0xcc) = 0x05000002;
    REG32(0xd0) = 0xa2600004;
    REG32(0xd4) = (uint32_t)(raster_control+1);
    REG32(0xd8) = 0x04000000;
    REG32(0xdc) = 0xa2600001;
    /* Arm DMA during VBlank before preparing later segments. Starting the
       stream after line zero shifts every table entry by a scanline. */
    prepare_queen_raster();
}

/* The save prompt raises the Game Boy window during gameplay, before the
   beam reaches the HUD. Apply WY at the time of the register write. */
void write_window_y(uint8_t wy) {
    ram[0x7f4a] = wy;
#ifdef WIDE_HUD
    if (!displayed_arrival) REG16(0x16) = 0 - wy - VIEW_Y;
    if (!displayed_scenery && (!hud_playing() || rd(0xd08b) == 0x11 || rd(0xd00e)))
        REG16(0x1e) = 0 - wy - VIEW_Y;
#else
    REG16(0x16) = REG16(0x1e) = 0 - wy - VIEW_Y;
#endif
#ifdef WIDE_HUD
    if (hud_playing() && rd(0xd08b) != 0x11) {
        /* Only the second window row contains the pickup or save message. */
        REG16(0x44) = wy < 136 ? ((VIEW_Y+wy+8) << 8) | (VIEW_Y+144) : 0;
        return;
    }
#endif
    REG16(0x44) = ((VIEW_Y + (wy < 144 ? wy : 144)) << 8) | (VIEW_Y+144);
}

#ifdef WIDE_HUD
/* A file load restores LCDC before the wide room maps and HUD are ready.
   Hold the black backdrop (0x4000) until a normal frame stages DISPCNT. */
static unsigned first_room_display __attribute__((section(".ewram")));
#endif

/* Credits fade to white. The Game Over transfer uses the black backdrop. */
void blank_lcd_load(void) {
#ifdef WIDE_HUD
    if (title_loaded && rd(0xff9b) == 3) first_room_display = 0x4000;
#endif
    REG32(0xb8) = REG32(0xc4) = REG32(0xd0) = REG32(0xdc) = 0;
    REG16(0) = (rd(0xff9b) == 0x12 || (warm_boot && rd(0xff9b) == 7)) ? 0x80 : 0x4000;
}

#ifdef WIDE_HUD
static void present_room_frame(unsigned after_vblank) {
#else
void present_lcd(void) {
#endif
    REG32(0xb8) = REG32(0xc4) = REG32(0xd0) = REG32(0xdc) = 0;
#ifdef WIDE_HUD
    unsigned varia=rd(0xd045)&64;
    if (map_display(~REG16(0x130) & 1023, colors_surface,
                    varia ? pose_samusVariaSuit : pose_samusPowerSuit,
                    varia ? obj_samusVariaSuit : obj_samusPowerSuit)) {
        if (wide_projectile_fx_enabled) wide_present_projectile_fx(0);
        raster_active = 0;
        return;
    }
    map_visit();
#endif
    unsigned lcd = rd(0xff40);
    if (warm_boot && lcd == 0x80) {
        REG16(0) = 0x4000;
        return;
    }
    if (warm_boot
#ifdef WIDE_HUD
        && !displayed_scenery
#endif
    ) REG16(0x46) = (VIEW_Y << 8) | (VIEW_Y+144);
    if (warm_boot && !(lcd & 128)) {
        blank_lcd_load();
        return;
    }
    unsigned objects_changed = update_tiles();
#ifdef REDUX_COLORS
    static unsigned recolor_remaining;
    if (select_redux_colors()) {
        recolor_remaining = 2048;
        queen_sprites_pending = 1;
    }
    if (recolor_remaining) {
        unsigned first = 2048 - recolor_remaining;
        for (unsigned i = first; i < first + 256; i++)
            set_map_entry(i, ram[0x1800+i]);
        recolor_remaining -= 256;
    }
#endif
    update_maps(lcd);
    queen_raster_masks = rd(0xd08b) == 0x11 && (lcd & 128) &&
        (rd(0xffff) & 2) && (rd(0xff41) & 0x40);
    static unsigned sprite_mode;
    if (queen_sprites_pending || (lcd & 6) != sprite_mode || (masked_objects && objects_changed)) {
        queen_sprites_pending = 0;
        sprite_mode = lcd & 6;
        update_sprites();
    }
#ifdef REDUX_COLORS
#ifdef WIDE_HUD
    /* File setup still shows the title until LoadB switches off the LCD.
       Prepare the room normally but keep the title palette and layer live. */
    unsigned mode=rd(0xff9b);
    if (title_loaded && (lcd&128) && (mode==0x0b || mode==0x0c || mode==2 || mode==3))
        return;
#endif
    upload_redux_colors();
#else
    palette(BG_PALETTE + 1, rd(0xff47));
    palette(OBJ_PALETTE, rd(0xff48));
    palette(OBJ_PALETTE + 16, rd(0xff49));
#endif

    unsigned scene_map = 28 + ((lcd >> 3) & 1);
    unsigned window_map = 28 + ((lcd >> 6) & 1);
#if defined(REDUX_COLORS) && !defined(WIDE_HUD)
    REG16(0x48) = 0x151a;
#endif
#ifdef WIDE_HUD
    enum scenery style = displayed_scenery;
    if (style == NONE) {
#endif
        REG16(0x08) = 3 | scene_map << 8;
        REG16(0x0a) = 3 | window_map << 8;
        REG16(0x0c) = 1 | 4 | scene_map << 8;
        REG16(0x0e) = 1 | 4 | window_map << 8;
        REG16(0x10) = REG16(0x18) = rd(0xff43) - VIEW_X;
        REG16(0x12) = REG16(0x1a) = rd(0xff42) - VIEW_Y;
#ifdef WIDE_HUD
    } else {
        /* BG1 remains the cartridge's live message window. The other
           layers and their scroll registers were latched during VBlank. */
        if (!displayed_arrival) REG16(0x0a) = 3 | window_map << 8;
    }
#endif
    unsigned wx = rd(0xff4b), wy = rd(0xff4a);
#ifdef WIDE_HUD
    if (!displayed_arrival) REG16(0x14) = 7 - wx - VIEW_X;
    if (style == NONE) REG16(0x1c) = 7 - wx - VIEW_X;
#else
    REG16(0x14) = REG16(0x1c) = 7 - wx - VIEW_X;
#endif
    write_window_y(wy);
    REG16(0x40) = ((VIEW_X + (wx > 7 ? wx-7 : 0)) << 8) | (VIEW_X+160);
    unsigned window = (lcd & 0x20) && wx < 167 && wy < 144 ? 0x2000 : 0;
    unsigned display = (lcd & 0x80) ? 0x5f40 | window : rd(0xff9b) == 0x12 ? 0x80 : 0x4000;
#ifdef WIDE_HUD
    if (first_room_display) {
        if (after_vblank && mode == 4 && (lcd & 128)) first_room_display = display;
        display = 0x4000;
    }
#endif
    REG16(0) = display;
#ifdef WIDE_HUD
    unsigned playing = hud_playing();
    /* World raises the same window for pickups. Identify the SAVE lettering
       in its second row so the outline follows both halves of a pillar save. */
    show_save_border((mode == 4 || mode == 9) && wy == 128 && wx == 7 &&
                     (lcd & 0xe0) == 0xe0 && !rd(0xd00e) && world_word(0x9c21) == 0xc0d2);
    draw_minimap(playing && (lcd & 128));
    draw_wide_hud(playing && (lcd & 128));
    draw_recharge(playing && (lcd & 128));
    if (wide_projectile_fx_enabled) wide_present_projectile_fx((display & 0x1000) && (lcd & 2));
    if (displayed_arrival && playing && style == SURFACE) {
        for (unsigned i=0; i<40; i++) {
            if (displayed_arrival<=arrival_lift) OAM[4*i]=0x200;
            else OAM[4*i+2] |= 1<<10;
        }
    }
    if (style == NONE) REG16(0x48) = 0x151a;
    if (playing) {
        if (style == NONE) wide_window(NONE);
    } else {
        REG16(0x42) = VIEW_X << 8 | (VIEW_X+160);
        REG16(0x46) = VIEW_Y << 8 | (VIEW_Y+144);
        REG16(0x4a) = 0;
    }
#endif
#ifdef REDUX_COLORS
    present_title();
#endif
    begin_raster();
}

#ifdef WIDE_HUD
void present_lcd(void) {
    present_room_frame(0);
}
#endif

volatile unsigned scene_frames, fault_address, fault_bank;
unsigned missing(unsigned pc) {
    fault_address = pc;
    fault_bank = map_bank;
    REG16(0) = 0;
    BG_PALETTE[0] = 31;
    for (;;) {}
}

void game_main(void) {
    REG16(0x204) = 0x4317;  /* cartridge prefetch and ROM wait states */
    REG16(0) = 0x80;
    for (unsigned i = 0; i < 128; i++) OAM[i*4] = 0x200;
    BG_PALETTE[0] = 0;
    REG16(0x42) = VIEW_X << 8 | (VIEW_X+160);
    REG16(0x46) = VIEW_Y << 8 | (VIEW_Y+144);
    REG16(0x48) = 0x151a; /* window 0 HUD, window 1 scene, both with OBJ */
    REG16(0x4a) = 0;
#ifdef WIDE_HUD
    init_wide_hud();
    if (wide_projectile_fx_enabled) wide_init_projectile_fx();
#endif
    scene_init();
    for (;;) {
        while (REG16(6) >= 160) {}
        while (REG16(6) < 160) {}
#ifdef WIDE_HUD
        prepare_scenery(0);
        scenery_vblank();
        /* Publish scroll and maps before revealing the first room. Room
           preparation can extend past VBlank on the initial file load. */
        if (first_room_display & 0x0100) {
            REG16(0) = first_room_display;
            first_room_display = 0;
        }
#endif
        scene_vblank();
        /* During credits loading, present the LCD state reached by this
           transfer. The last chunk restores the display before the next IRQ. */
        unsigned loading_screen = lcd_load_active && loads_full_screen(rd(0xff9b));
#ifdef WIDE_HUD
        if (!loading_screen) present_room_frame(1);
        scene_step(~REG16(0x130) & 0x3ff);
#else
        if (!loading_screen) present_lcd();
        scene_step(~REG16(0x130) & 255);
#endif
        if (loading_screen && lcd_load_active) present_lcd();
        if (warm_boot && !(rd(0xff40) & 128)) update_tiles();
#ifdef WIDE_HUD
        /* Stage room-entry tile lookups here so the next VBlank only
           needs to compose and publish the two maps. */
        if (!front_valid && wide_playfield()) prepare_scenery(1);
#endif
        scene_frames++;
    }
}
