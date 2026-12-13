#include "../replay.h"
#include <string.h>

enum { fire = 2, pause_key = 8, right = 16, left = 32, up = 64, down = 128,
       missile_key = 256, aim_key = 512 };
enum { live_oam = 40, first_effect = 111, effect_slots = 3, first_effect_tile = 578 };
enum { shot_table = 0xdd00 };

static struct game standard;
static const char *names[] = {"power", "ice", "wave", "spazer", "plasma", "missile", "ice-hit"};

static void equal_gameplay(void) {
    static const unsigned words[] = {0xffc0,0xffc2,0xffc8,0xffca,0xd051,0xd053,0xd066,0xd086};
    static const unsigned bytes[] = {0xff97,0xff9b,0xd00e,0xd020,0xd04d,0xd055,0xd058,0xd08a,0xd09a};
    for (unsigned i = 0; i < sizeof words / sizeof *words; i++)
        if (get(&standard, words[i], 2) != get(&port, words[i], 2))
            fail("Projectile Effects changed a gameplay word");
    for (unsigned i = 0; i < sizeof bytes / sizeof *bytes; i++)
        if (get(&standard, bytes[i], 1) != get(&port, bytes[i], 1)) {
            fprintf(stderr, "$%04x base %u, effects %u\n", bytes[i],
                    get(&standard, bytes[i], 1), get(&port, bytes[i], 1));
            fail("Projectile Effects changed a gameplay byte");
        }
    for (unsigned i = 0; i < 0x60; i++)
        if (get(&standard, shot_table+i, 1) != get(&port, shot_table+i, 1))
            fail("Projectile Effects changed a projectile or bomb slot");
    for (unsigned i = 0; i < 160; i++)
        if (get(&standard, 0xfe00+i, 1) != get(&port, 0xfe00+i, 1))
            fail("Projectile Effects changed the game's sprite transfer");
}

static void pair(unsigned keys) {
    frame++;
    step(&standard, keys);
    step(&port, keys);
    equal_gameplay();
}

static void hold(unsigned keys, unsigned frames) {
    while (frames--) pair(keys);
}

static void write_both(unsigned address, unsigned value) {
    standard.core->busWrite8(standard.core, standard.base+address, value);
    port.core->busWrite8(port.core, port.base+address, value);
}

static unsigned obj_attr(struct game *g, unsigned obj, unsigned field) {
    return g->core->busRead16(g->core, 0x07000000+8*obj+2*field);
}

static unsigned enabled(struct game *g, unsigned obj) {
    return !(obj_attr(g, obj, 0) & 512);
}

static void expect_no_impact(void) {
    for (unsigned obj = first_effect + effect_slots; obj < first_effect + 2*effect_slots; obj++)
        if (enabled(&standard, obj) || enabled(&port, obj))
            fail("Ice impact appeared without an Ice Beam enemy hit");
}

static void expect_no_effects(void) {
    expect_no_impact();
    for (unsigned i = 0; i < effect_slots; i++)
        if (enabled(&standard, first_effect+i) || enabled(&port, first_effect+i))
            fail("Projectile effect survived without a displayed shot");
}

static int is_shot(unsigned tile) {
    return (tile >= 0x7e && tile <= 0x7f) || (tile >= 0x98 && tile <= 0x99) ||
           (tile >= 576 && tile <= 577);
}

/* Read the baseline suit's actual opaque pixels, including flipped World
   tiles, scratch tiles and the 64x64 diagonal pose. Check the wake art
   itself: sprite priority could otherwise conceal an overlap in the image. */
static void mark_suit(unsigned char pixels[160][240]) {
    for (unsigned obj=0;obj<live_oam;obj++) {
        unsigned source=get(&standard,0xfe02+4*obj,1);
        unsigned a=obj_attr(&standard,obj,0), b=obj_attr(&standard,obj,1);
        unsigned tile=obj_attr(&standard,obj,2)&1023;
        if ((a&512) || (tile!=512 && (source>=0x7b || is_shot(tile)))) continue;
        int w=tile==512 ? ((a>>14)==2 ? 32 : 64) : 8;
        int h=tile==512 ? 64 : (a>>14)==2 ? 16 : 8;
        for (int row=0;row<h;row++) for (int col=0;col<w;col++) {
            int u=b&4096 ? w-1-col : col, v=b&8192 ? h-1-row : row;
            unsigned part=(v/8)*(w/8)+u/8;
            unsigned word=standard.core->busRead32(standard.core,0x06010000+32*(tile+part)+4*(v%8));
            unsigned x=(b+col)&511, y=(a+row)&255;
            if (x<240 && y<160 && ((word>>(4*(u%8)))&15)) pixels[y][x]=1;
        }
    }
}

struct power_pixel { int x, y; };

static void check_power_gap(const struct power_pixel *first, unsigned first_count,
                            const struct power_pixel *next, unsigned next_count) {
    int closest = 32;
    for (unsigned i = 0; i < first_count; i++)
        for (unsigned j = 0; j < next_count; j++) {
            int dx = abs(first[i].x-next[j].x), dy = abs(first[i].y-next[j].y);
            int steps = dx > dy ? dx : dy;
            if (steps < closest) closest = steps;
        }
    if (closest != 2) fail("Expected one empty pixel between Power Beam silhouettes");
}

/* Compare both reduced stamps to the live bolt tile. Ignore missing ink only near
   the player, where the renderer deliberately trims the wake. */
static void check_power_ghost(unsigned tile, unsigned source, int dx, int dy,
                               unsigned x, unsigned y, const uint8_t suit[160][240]) {
    unsigned bolt = obj_attr(&standard, source, 2) & 1023;
    int diagonal = dx && dy;
    int anchor_x = !dx ? 15 : diagonal ? 21 : 26;
    int anchor_y = !dy ? 15 : diagonal ? 21 : 26;
    int near_suit = 0;
    for (int row = -12; row < 44 && !near_suit; row++) {
        unsigned py = (y+row)&255;
        if (py >= 160) continue;
        for (int col = -12; col < 44; col++) {
            unsigned px = (x+col)&511;
            if (px < 240 && suit[py][px]) { near_suit = 1; break; }
        }
    }
    uint8_t expected[32][32] = {0};
    const unsigned near_x[] = {1, 3, 5}, near_y[] = {2, 4, 6};
    const unsigned far_x[] = {diagonal ? 2 : 1, 4}, far_y[] = {1, 4};
    for (unsigned echo = 0; echo < 2; echo++) {
        const unsigned *xs = echo ? far_x : near_x, *ys = echo ? far_y : near_y;
        int size = echo ? 2 : 3;
        int offset = (diagonal ? 5 : 6) + 3 * echo;
        int left = anchor_x-size/2-(dx ? offset : 0), top = anchor_y-size/2-(dy ? offset : 0);
        for (int row = 0; row < size; row++) {
            unsigned sy = diagonal ? 7-ys[row] : ys[row];
            unsigned bits = standard.core->busRead32(standard.core,0x06010000+32*bolt+4*sy);
            for (int col = 0; col < size; col++) {
                unsigned ink = (bits >> (4*xs[col])) & 15;
                if (ink) expected[top+row][left+col] = ink + 2*echo;
            }
        }
    }
    struct power_pixel head[64], echoes[2][9];
    unsigned head_count = 0, counts[2] = {0};
    unsigned attr1 = obj_attr(&standard, source, 1);
    int sx = (((int)(attr1 & 511)-(int)x+256) & 511)-256;
    int sy = (((int)(obj_attr(&standard, source, 0) & 255)-(int)y+128) & 255)-128;
    for (int row = 0; row < 8; row++) {
        unsigned bits = standard.core->busRead32(standard.core,0x06010000+32*bolt+4*row);
        for (int col = 0; col < 8; col++, bits >>= 4)
            if (bits & 15)
                head[head_count++] = (struct power_pixel){
                    sx + (attr1 & 0x1000 ? 7-col : col), sy + (attr1 & 0x2000 ? 7-row : row)};
    }
    for (unsigned row=0; row<32; row++) for (unsigned block=0; block<4; block++) {
        unsigned part=4*(row/8)+block;
        unsigned bits=port.core->busRead32(port.core,0x06010000+32*(tile+part)+4*(row%8));
        for (unsigned col=0; col<8; col++, bits>>=4) {
            unsigned ink=bits&15, shade=expected[row][8*block+col];
            if (!ink && near_suit) continue;
            if ((shade == 0 && ink != 0) || (shade == 1 && ink != 4 && ink != 10) ||
                (shade == 2 && ink != 11) || (shade == 3 && ink != 10) ||
                (shade == 4 && ink != 5) || shade > 4)
                fail("Power afterimage differs from the original bolt silhouette or shading");
            if (ink) {
                unsigned echo = shade > 2;
                int u = 8*block+col, v = row;
                echoes[echo][counts[echo]++] = (struct power_pixel){dx < 0 ? 31-u : u, dy < 0 ? 31-v : v};
            }
        }
    }
    if (!near_suit) {
        check_power_gap(head,head_count,echoes[0],counts[0]);
        check_power_gap(echoes[0],counts[0],echoes[1],counts[1]);
    }
}

static unsigned check_pixels(unsigned weapon, int dx, int dy, int missile_travel, unsigned *visible) {
    /* The original sprite entries stay byte-identical. Allow differences
       only at the opaque pixels of the new objects, after hardware clipping. */
    for (unsigned i = 0; i < live_oam; i++)
        for (unsigned field = 0; field < 3; field++)
            if (obj_attr(&standard, i, field) != obj_attr(&port, i, field))
                fail("Projectile Effects changed an original native sprite");

    expect_no_impact();
    uint8_t footprint[160][240] = {0};
    unsigned char suit[160][240] = {0};
    mark_suit(suit);
    unsigned matched = 0, effects = 0;
    for (unsigned i = 0; i < effect_slots; i++) {
        unsigned obj = first_effect+i;
        if (enabled(&standard, obj)) fail("Effects appeared in the standard build");
        if (!enabled(&port, obj)) continue;
        effects++;
        unsigned attr1 = obj_attr(&port, obj, 1);
        unsigned x = attr1 & 511, y = obj_attr(&port, obj, 0) & 255;
        unsigned tile = obj_attr(&port, obj, 2) & 1023;
        if (tile != first_effect_tile + 16*i || (attr1 >> 14) != 2)
            fail("Expected a 32x32 wake in its reserved tiles");
        if (((attr1 >> 12) & 1) != (dx < 0) || ((attr1 >> 13) & 1) != (dy < 0))
            fail("Wake flipped away from its firing direction");
        int anchor_x = !dx ? 15 : !dy ? 26 : 21;
        int anchor_y = !dy ? 15 : !dx ? 26 : 21;
        if (dx < 0) anchor_x = (weapon == 0 ? 32 : 31)-anchor_x;
        if (dy < 0) anchor_y = (weapon == 0 ? 32 : 31)-anchor_y;
        unsigned found = 0, bolt_source = 0;
        for (unsigned source = 0; source < live_oam && !found; source++) {
            if (!enabled(&port, source) || !is_shot(obj_attr(&port, source, 2) & 1023))
                continue;
            int sx = (int)(obj_attr(&port, source, 1) & 511);
            int sy = (int)(obj_attr(&port, source, 0) & 255);
            int rx = ((sx-(int)x+256)&511)-256, ry = ((sy-(int)y+128)&255)-128;
            if (weapon == 2) {
                /* Wave moves its origin inside the tile as it rounds a crest.
                   Its ribbon must pass through the center of the live bolt. */
                int col = rx + 4, row = ry + 4;
                if ((unsigned)col >= 32 || (unsigned)row >= 32) continue;
                if (dx < 0) col = 31-col;
                if (dy < 0) row = 31-row;
                unsigned part = (row/8)*4 + col/8;
                unsigned bits = port.core->busRead32(port.core, 0x06010000+32*(tile+part)+4*(row%8));
                found = (bits >> (4*(col%8))) & 15;
            } else if (rx == anchor_x-4 && ry == anchor_y-4) {
                found = 1;
                bolt_source = source;
            }
        }
        if (!found) fail("Projectile effect lost its source sprite");
        if (weapon == 0) check_power_ghost(tile,bolt_source,dx,dy,x,y,suit);
        for (unsigned part = 0; part < 16; part++) {
            for (unsigned row = 0; row < 8; row++) {
                unsigned bits = port.core->busRead32(port.core, 0x06010000+32*(tile+part)+4*row);
                for (unsigned col = 0; col < 8; col++, bits >>= 4) {
                    if (!(bits & 15)) continue;
                    unsigned tx = 8*(part%4)+col, ty = 8*(part/4)+row;
                    int col_px = dx < 0 ? 31-tx : tx, row_px = dy < 0 ? 31-ty : ty;
                    int ox = col_px-anchor_x, oy = row_px-anchor_y;
                    int depth = -ox*dx-oy*dy, cross = ox*dy-oy*dx;
                    if (missile_travel >= 0 && depth > missile_travel)
                        fail("Missile exhaust reached behind its launch point");
                    if (weapon == 1 && depth >= (dx && dy ? 14 : 10) && cross != 0)
                        fail("Ice trail spread sideways behind the bolt");
                    if (weapon == 3 && depth >= (dx && dy ? 17 : 12) &&
                        (cross < -1 || cross > 1))
                        fail("Spazer tip flared outside its bolt's centerline");
                    unsigned px = (x+col_px)&511, py = (y+row_px)&255;
                    if (px < 240 && py < 160) {
                        if (suit[py][px]) fail("Opaque trail ink intersects Samus");
                        footprint[py][px] = 1;
                    }
                }
            }
        }
    }

    for (unsigned y = 0; y < 160; y++)
        for (unsigned x = 0; x < 240; x++) {
            unsigned pixel = 256*y+x;
            if (((standard.pixels[pixel] ^ port.pixels[pixel]) & M_COLOR_WHITE) == 0) continue;
            if (!footprint[y][x]) fail("Pixel outside projectile wake changed");
            matched++;
        }
    *visible = matched;
    return effects;
}

static void equip(unsigned weapon) {
    if (!weapon || weapon == 8) return;
    /* Grant the beam type for this landing-site fixture. Use the actual
       status menu to load its tiles and update the palette. */
    write_both(0xd055, weapon);
    write_both(0xd04d, weapon);
    hold(pause_key, 1); hold(0, 20);
    hold(fire, 1); hold(0, 8);
    hold(1, 1); hold(0, 8);
    hold(pause_key, 1); hold(0, 20);
    if (get(&port, 0xff9b, 1) != 4 || get(&port, 0xd04d, 1) != weapon)
        fail("Could not equip beam from the suit status screen");
}

static void start_at_ship(void) {
    frame = 0;
    boot_to_ship(&standard);
    boot_to_ship(&port);
    pair(up);
    hold(right, 10);
    hold(0, 10);
    if (get(&port, 0xd058, 1) != 15 || get(&port, 0xd020, 1) != 0 ||
        get(&port, 0xd09a, 1) != 0x39 || get(&port, 0xd051, 2) != 0x99 ||
        get(&port, 0xd053, 2) != 0x30)
        fail("Expected the fresh landing room and inventory");
    expect_no_effects();
}

static void screenshot(const char *dir, struct game *g, unsigned style, const char *suffix, int update) {
    char path[512];
    int length = update < 0
        ? snprintf(path, sizeof path, "%s/%s-%s.ppm", dir, names[style], suffix)
        : snprintf(path, sizeof path, "%s/%s-%s-%02d.ppm", dir, names[style], suffix, update);
    if (length < 0 || (size_t)length >= sizeof path) fail("Projectile capture path is too long");
    FILE *f = fopen(path, "wb");
    if (!f) fail(path);
    fprintf(f, "P6\n240 160\n255\n");
    for (unsigned y = 0; y < 160; y++)
        for (unsigned x = 0; x < 240; x++) {
            color_t c = g->pixels[256*y+x];
            unsigned char rgb[] = {c&255,(c>>8)&255,(c>>16)&255};
            fwrite(rgb, 1, 3, f);
        }
    if (fclose(f)) fail("Could not write projectile screenshot");
}

static void capture_pair(const char *captures, unsigned style, int update) {
    screenshot(captures, &standard, style, "standard", update);
    screenshot(captures, &port, style, "effects", update);
}

static void fire_each_weapon(const char *captures, bool sequence) {
    for (unsigned style = 0; style < 6; style++) {
        unsigned weapon = style == 5 ? 8 : style;
        start_at_ship();
        equip(weapon);
        pair(down);
        hold(aim_key, 5);
        if (sequence) capture_pair(captures, style, 0);
        pair(aim_key | fire | (weapon == 8 ? missile_key : 0));
        if (sequence) capture_pair(captures, style, 1);
        unsigned slot = shot_table + (weapon == 8 ? 0x20 : 0);
        if (get(&port, slot, 1) != weapon || get(&port, slot+6, 1) != 1)
            fail("Expected a normally fired diagonal shot");
        int launch_x = get(&port, slot+3, 1), launch_y = get(&port, slot+2, 1);
        unsigned most = 0, peak = 0, displayed = 0;
        for (unsigned i = 1; i <= 24; i++) {
            pair(aim_key);
            /* The stationary camera lets the slot coordinates measure actual
               advance along the diagonal, including fractional rounding. */
            int travel = weapon == 8 ? (int)get(&port, slot+3, 1)-launch_x +
                                       launch_y-(int)get(&port, slot+2, 1) : -1;
            unsigned shown, trails = check_pixels(weapon, 1, -1, travel, &shown);
            if (trails > most) most = trails;
            if (shown > peak) peak = shown;
            displayed += shown;
            if (sequence) capture_pair(captures, style, i+1);
            else if (i == (weapon == 8 ? 24u : 16u) && captures)
                capture_pair(captures, style, -1);
        }
        /* The two compact diagonal Power echoes contain eight opaque pixels together. */
        unsigned minimum_peak = weapon == 0 ? 8 : 9;
        if (peak < minimum_peak || most != (weapon == 3 || weapon == 4 ? 3u : 1u)) {
            fprintf(stderr, "%s: at most %u trails, %u changed pixels across the replay\n",
                    names[style], most, displayed);
            fail("A weapon did not display all its expected trails");
        }
        if (style == 0) {
            pair(pause_key);
            hold(0, 12);
            if (get(&port, 0xff9b, 1) != 8) fail("Missing pause screen during flight");
            expect_no_effects();
            pair(pause_key);
            hold(0, 12);
        }
        /* Give the two slower shots more screen time in the reference clips. */
        if (sequence && (weapon == 2 || weapon == 8)) {
            for (unsigned update = 26; update <= 37; update++) {
                pair(aim_key);
                unsigned shown;
                check_pixels(weapon, 1, -1, -1, &shown);
                capture_pair(captures, style, update);
            }
        }
        hold(0, 64);
        if (get(&port, slot, 1) != 0xff) fail("Shot did not expire after firing");
        expect_no_effects();
        printf("%s: %u trail%s, %u changed display pixels across 24 updates, peak %u\n",
               names[style], most, most == 1 ? "" : "s", displayed, peak);
    }
}

static void check_running_shots(void) {
    for (unsigned style=0;style<6;style++) {
        unsigned weapon=style==5 ? 8 : style;
        for (int dx=-1;dx<=1;dx+=2) {
            start_at_ship();
            equip(weapon);
            unsigned move=dx>0 ? right : left;
            hold(move,6);
            pair(move | fire | (weapon==8 ? missile_key : 0));
            unsigned slot=shot_table+(weapon==8 ? 0x20 : 0);
            if (get(&port,slot,1)!=weapon) fail("Expected a normally fired running shot");
            int launch=(int8_t)(get(&port,slot+3,1)-get(&port,0xffc2,1));
            unsigned peak=0;
            for (unsigned i=0;i<32;i++) {
                pair(move);
                if (weapon==8 && dx==1 && get(&port,slot,1)!=8)
                    fail("Running missile expired during launch");
                int gap=(int8_t)(get(&port,slot+3,1)-get(&port,0xffc2,1));
                unsigned shown;
                check_pixels(weapon,dx,0,weapon==8 ? dx*(gap-launch) : -1,&shown);
                if (shown>peak) peak=shown;
            }
            if (!peak || (weapon==8 && dx==1 && peak<30)) fail("Running shot never developed a wake");
        }
    }
}

static void check_directions(unsigned weapon) {
    static const struct { unsigned direction, aim; int dx, dy; } directions[] = {
        {1,0,1,0}, {2,0,-1,0}, {4,0,0,-1}, {8,0,0,1},
        {2,1,-1,-1}, {1,2,1,1}, {2,2,-1,1},
    };
    start_at_ship();
    for (unsigned i = 0; i < sizeof directions / sizeof *directions; i++) {
        /* Start in open sky so every axis can be checked before the shot
           exits the viewport or reaches the hull. World moves the shot. */
        static const unsigned sx = 130, sy = 32;
        unsigned old_scroll_x = get(&port, 0xc206, 1), old_scroll_y = get(&port, 0xc205, 1);
        unsigned shot[] = {weapon,directions[i].direction, sy+8+old_scroll_y, sx-32+old_scroll_x,
                           0,0,directions[i].aim,128,128};
        for (unsigned k = 0; k < sizeof shot / sizeof *shot; k++)
            write_both(shot_table+k, shot[k]);
        unsigned displayed = 0;
        for (unsigned f = 0; f < 11; f++) {
            pair(0);
            unsigned shown;
            check_pixels(weapon, directions[i].dx, directions[i].dy, -1, &shown);
            displayed += shown;
        }
        if (weapon == 1 && directions[i].direction == 8 && get(&port, shot_table, 1) != 255)
            fail("Downward Ice shot did not hit the hull");
        if (!displayed) {
            fprintf(stderr, "direction %u, diagonal %u\n", directions[i].direction, directions[i].aim);
            fail("Missing a visible effect in one of the tested directions");
        }
        hold(0, 70);
        expect_no_effects();
    }
}

/* Follow the verified passage inputs to a real cave enemy. Giving the beam
   through the Suit page is the only inventory change in this fixture. */
static void cave_approach(const char *route) {
    FILE *f = fopen(route, "r");
    if (!f) fail(route);
    boot_to_ship(&standard);
    boot_to_ship(&port);
    unsigned update = 0, count, keys;
    char row[128];
    while (update < 1094 && fgets(row, sizeof row, f)) {
        if (sscanf(row, "%u %x", &count, &keys) != 2) continue;
        while (count-- && update < 1094) {
            pair(keys);
            if (++update == 950) equip(1);
        }
    }
    fclose(f);
    if (update != 1094 || get(&port, 0xd058, 1) != 10)
        fail("Ice impact fixture missed the first cave");
}

static void check_enemy_hit(const char *route, const char *captures) {
    cave_approach(route);
    unsigned displayed = 0, changed = 0, phases = 0, moved = 0;
    int first_x = 0, contact_x = 0;
    const unsigned enemy = 0xc620;
    for (unsigned i = 0; i < 44; i++) {
        /* The displayed OAM precedes the next camera simulation step. */
        int displayed_camera = get(&port, 0xffca, 2);
        pair(i == 2 ? aim_key | fire : i < 20 ? aim_key : right);
        if (captures) capture_pair(captures, 6, i);
        for (unsigned j = 0; j < 32; j++)
            if (get(&standard, enemy+j, 1) != get(&port, enemy+j, 1))
                fail("Ice impact changed the cave enemy's state");
        unsigned obj = first_effect+effect_slots;
        if (!enabled(&port, obj)) {
            if (displayed && get(&port, enemy+11, 1) == 0)
                fail("The cave enemy thawed before the end of the fixture");
            continue;
        }
        if (enabled(&standard, obj) || get(&port, shot_table, 1) != 255 || i < 16)
            fail("Ice crystal appeared before the bolt hit");
        unsigned tile = obj_attr(&port, obj, 2) & 1023;
        unsigned phase = (tile - first_effect_tile - 16*effect_slots) / 16;
        if (phase >= 7) fail("Unexpected ice impact art");
        phases |= 1u << phase;
        int x = obj_attr(&port, obj, 1) & 511, y = obj_attr(&port, obj, 0) & 255;
        if (!displayed) {
            /* The bolt slot retains its last position after World retires it.
               This cave has zero horizontal look offset at the contact. */
            int raw = (get(&port, shot_table+3, 1) + 4 - get(&port, 0xc206, 1)) & 255;
            if (x + 16 != raw + 32) fail("Crystal missed the Ice Beam contact");
            first_x = x;
            contact_x = x + displayed_camera;
        }
        if (x + displayed_camera != contact_x)
            fail("Ice impact drifted with the camera");
        if (x != first_x) moved++;
        unsigned dots = 0;
        for (int row = 0; row < 160; row++)
            for (int col = 0; col < 240; col++) {
                if (!((standard.pixels[256*row+col] ^ port.pixels[256*row+col]) & M_COLOR_WHITE))
                    continue;
                if ((unsigned)(row-y) >= 32 || (unsigned)(col-x) >= 32)
                    fail("Changed pixel outside the ice impact");
                dots++;
            }
        if (dots > changed) changed = dots;
        displayed++;
    }
    if (!get(&port, enemy+11, 1) || phases != 127 || displayed != 18 || changed < 25 || !moved)
        fail("Expected a visible seven-stage crystal at the frozen enemy while scrolling");
    expect_no_effects();
    printf("Ice hit the cave enemy. Crystal lasted %u updates, peak %u visible pixels.\n", displayed, changed);

    /* Fire Power on the identical approach. It must hit the same enemy, too. */
    cave_approach(route);
    write_both(0xd04d, 0);
    write_both(0xd055, 0);
    unsigned exploded = 0;
    for (unsigned i = 0; i < 44; i++) {
        pair(i == 2 ? aim_key | fire : i < 20 ? aim_key : right);
        expect_no_impact();
        if (get(&port,enemy+14,1)!=get(&standard,enemy+14,1)) fail("Power impact changed enemy death state");
        exploded |= get(&port,enemy+14,1) & 0xf0;
    }
    if (!exploded)
        fail("Power control missed the cave enemy");
}

int main(int argc, char **argv) {
    bool sequence = argc == 5 && !strcmp(argv[3], "--frames");
    bool impact = (argc == 5 || argc == 6) && !strcmp(argv[3], "--impact");
    if (argc != 3 && argc != 4 && !sequence && !impact) {
        fprintf(stderr, "Usage: %s STANDARD_ROM EFFECTS_ROM [[--frames] CAPTURE_DIRECTORY | --impact ROUTE [CAPTURE_DIRECTORY]]\n", argv[0]);
        return 2;
    }
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&standard, argv[1], 1);
    start(&port, argv[2], 1);
    if (impact) {
        check_enemy_hit(argv[4], argc == 6 ? argv[5] : NULL);
    } else {
        fire_each_weapon(sequence ? argv[4] : argc == 4 ? argv[3] : NULL, sequence);
        check_running_shots();
        check_directions(0);
        check_directions(1);
        puts("All weapon trails, eight directions, pause and expiry passed. Gameplay state matched.");
    }
    stop(&port);
    stop(&standard);
    mStandardLoggerDeinit(&logger);
    return 0;
}
