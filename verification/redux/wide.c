#include "../replay.h"

static unsigned char cartridge[0x40000];
static unsigned checked, spawn_left, spawn_right, drawn_left, drawn_right, farthest_shot;

void load_wide_reference(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f || fread(cartridge, 1, sizeof cartridge, f) != sizeof cartridge)
        fail("Could not read World room layouts");
    fclose(f);
}

static unsigned displayed_hash(unsigned x,unsigned y,unsigned w,unsigned h) {
    unsigned hash=2166136261u;
    for (unsigned row=y;row<y+h;row++)
        for (unsigned col=x;col<x+w;col++)
            if (!(x==0 && y==28 && row<36 && col>=210))
                hash=(hash^(port.pixels[256*row+col]&M_COLOR_WHITE))*16777619u;
    return hash;
}

void check_title_departure(void) {
    unsigned logo=displayed_hash(80,34,112,48);
    unsigned blackout=0, visible=0, hull=0, floor=0;
    for (unsigned i=0;i<40;i++) {
        step(&port,i==0 ? 8 : 0);
        if (!blackout && !(get(&port,0xff40,1)&128)) {
            if (i<3) fail("Missing file setup before the title blackout");
            blackout=1;
        }
        if (!blackout) {
            if (displayed_hash(80,34,112,48)!=logo)
                fail("Title changed before the file-loading blackout");
            continue;
        }
        unsigned lit=0;
        for (unsigned y=0;y<160 && !lit;y++)
            for (unsigned x=0;x<240;x++)
                lit |= port.pixels[256*y+x] & M_COLOR_WHITE;
        if (!lit) {
            if (visible) fail("Landing scene went black after the reveal");
            continue;
        }
        /* These terrain strips stay still while Samus materializes. Check
           the very first visible frame against the settled landing site. */
        unsigned upper=displayed_hash(0,60,144,30), lower=displayed_hash(0,120,64,39);
        if (!visible) {
            hull=upper;
            floor=lower;
        } else if (upper!=hull || lower!=floor) {
            fail("Incomplete ship or terrain appeared during file loading");
        }
        if (++visible==8 && get(&port,0xff9b,1)==4) return;
    }
    fail("Title failed to give way to a visible landing site");
}

static unsigned icon_frames, hurt_visible, hurt_blink;
static void check_suit_hit(void) {
    if (!get(&port,0xd04f,1) || get(&port,0xff9b,1)!=4) return;
    unsigned visible=0;
    for (unsigned j=0;j<40;j++) {
        unsigned addr=0x07000000+8*j;
        unsigned attr=port.core->busRead16(port.core,addr);
        if ((attr&512) || (port.core->busRead16(port.core,addr+4)>>12)!=13) continue;
        visible++;
        if (hurt_visible) continue;
        color_t ramp[3];
        for (unsigned i=0;i<3;i++) {
            unsigned c=port.core->busRead16(port.core,0x050003a2+2*i);
            if ((c&31)==((c>>5)&31) && (c&31)==(c>>10)) fail("Samus hit shade is gray");
            ramp[i]=mColorFrom555(c);
        }
        unsigned x=port.core->busRead16(port.core,addr+2)&511, y=attr&255, tones=0;
        for (unsigned dy=0;dy<8 && y+dy<160;dy++)
            for (unsigned dx=0;dx<8 && x+dx<240;dx++)
                for (unsigned i=0;i<3;i++)
                    if ((port.pixels[256*(y+dy)+x+dx]&M_COLOR_WHITE)==ramp[i]) tones|=1u<<i;
        if (tones && (tones&(tones-1))) hurt_visible++;
    }
    if (!visible) hurt_blink++;
}

static uint16_t source_star[5][8];

/* Capture the original title stars before gameplay takes over the display.
   Two bits per pixel retain each glint's original three brightness levels. */
void remember_title_stars(void) {
    const unsigned columns[] = {0, 2, 7, 18, 12};
    for (unsigned n=0; n<5; n++) {
        unsigned entry=port.core->busRead16(port.core,0x0600d000+2*(32+5+columns[n]));
        for (unsigned y=0; y<8; y++)
            for (unsigned x=0; x<8; x++) {
                unsigned ink=port.core->busRead8(port.core,0x06008000+64*entry+8*y+x);
                source_star[n][y] |= ((ink-1)&3) << (2*x);
            }
    }
}

static void expect_counter_position(void) {
    const unsigned slots[]={89,90,88,97}, xs[]={205,211,220,228|0x1000};
    for (unsigned i=0;i<4;i++) {
        unsigned addr=0x07000000+8*slots[i];
        if (port.core->busRead16(port.core,addr)!=28 ||
            port.core->busRead16(port.core,addr+2)!=xs[i])
            fail("Incorrect HUD count or Metroid icon position");
    }
}

static void check_door_fade(void) {
    static uint16_t normal[2][4];
    static unsigned seen, phases[2][2], previous_palette;
    unsigned table=get(&port,0xd80d,2), cave=table==0x5080;
    unsigned palette=get(&port,0xff47,1), door=get(&port,0xd00e,1);
    unsigned stable=palette==previous_palette;
    previous_palette=palette;
    if (frame==600 || frame==1156) {
        for (unsigned i=0; i<4; i++)
            normal[cave][i]=port.core->busRead16(port.core,0x05000022+2*i);
        seen |= 1<<cave;
    }
    if (stable && (palette==0xe7 || palette==0xfb)) {
        if (port.core->busRead16(port.core,0x04000008)!=0x1f03 ||
            port.core->busRead16(port.core,0x0400000e)!=0x1b03)
            fail("Room layers switched during a visible door fade");
        phases[cave][!!door] |= palette==0xfb ? 1 : 2;
    }
    if (stable && door && (seen & (1<<cave)) && palette!=255) {
        for (unsigned i=0; i<4; i++) {
            unsigned shade=((palette>>(2*i))+1)&3;
            if (port.core->busRead16(port.core,0x05000022+2*i)!=normal[cave][shade])
                fail("Destination colors appeared on the outgoing room");
        }
    }
    if (frame==1000 || frame==2720) {
        for (unsigned y=27; y<160; y++)
            for (unsigned x=0; x<240; x++)
                if (!(y>=28 && y<36 && ((x>=205 && x<219) || (x>=220 && x<236))) &&
                    (port.pixels[256*y+x] & M_COLOR_WHITE))
                    fail("Room artwork leaked through the door blackout");
    }
    if (frame==1156) {
        for (unsigned i=0; i<1024; i++) {
            unsigned tile=port.core->busRead16(port.core,0x0600d800+2*i)&1023;
            if (tile>=401 && tile<=405) fail("Surface stars leaked into the cave");
        }
    }
    if (frame==2900)
        for (unsigned room=0; room<2; room++)
            for (unsigned outgoing=0; outgoing<2; outgoing++)
                if (phases[room][outgoing]!=3) fail("Missing door fade phase");
}

/* Fork a live cave enemy; exercise both World base-palette choices. */
static void check_frozen_enemy(void) {
    static unsigned done;
    if (done || frame<1160 || get(&port,0xff48,1)!=0x93 ||
        get(&port,0xd058,1)!=10 || get(&port,0xd00e,1)) return;
    unsigned actor=0;
    for (unsigned a=0xc600;a<0xc800;a+=32)
        if (get(&port,a,1)==0) { actor=a; break; }
    if (!actor) return;
    void *state=malloc(port.core->stateSize(port.core));
    color_t *pixels=malloc(sizeof port.pixels);
    if (!state || !pixels || !port.core->saveState(port.core,state)) fail("Freeze fixture snapshot");
    memcpy(pixels,port.pixels,sizeof port.pixels);
    for (unsigned palette=0;palette<2;palette++) {
        if (!port.core->loadState(port.core,state)) fail("Freeze fixture restore");
        port.core->busWrite8(port.core,port.base+actor+4,palette*16);
        port.core->busWrite8(port.core,port.base+actor+5,0);
        port.core->busWrite8(port.core,port.base+actor+6,16);
        port.core->busWrite8(port.core,port.base+actor+11,1);
        for (unsigned f=0;f<6;f++) step(&port,0);
        unsigned seen=0;
        for (unsigned i=0;i<40;i++) {
            unsigned attr=get(&port,0xfe03+4*i,1);
            if (!(attr&2)) continue;
            unsigned oam=0x07000000+8*i;
            if (port.core->busRead16(port.core,oam)&512) continue;
            if ((port.core->busRead16(port.core,oam+4)>>12)!=1)
                fail("Frozen enemy did not use ice-blue palette");
            seen++;
        }
        if (!seen) fail("Freeze fixture did not draw frozen enemy");
        for (unsigned c=1;c<4;c++) {
            unsigned rgb=port.core->busRead16(port.core,0x05000220+2*c);
            if ((rgb>>10)<=(rgb&31)) fail("Frozen enemy palette is not blue");
        }
    }
    /* Drops reuse an enemy slot. Both base palettes and stale freeze state
       must render like a fresh pickup, across all three drop animations. */
    const unsigned drop_sprites[]={0xe0,0xec,0xee}, drop_types[]={1,2,4};
    color_t *drop_pixels=malloc(sizeof port.pixels);
    if (!drop_pixels) fail("Drop fixture pixels");
    for (unsigned drop=0;drop<3;drop++) {
        for (unsigned variant=0;variant<4;variant++) {
            if (!port.core->loadState(port.core,state)) fail("Drop fixture restore");
            port.core->busWrite8(port.core,port.base+actor+3,drop_sprites[drop]);
            port.core->busWrite8(port.core,port.base+actor+4,(variant&1)*16);
            port.core->busWrite8(port.core,port.base+actor+5,0);
            port.core->busWrite8(port.core,port.base+actor+6,variant&2 ? 16 : 0);
            port.core->busWrite8(port.core,port.base+actor+11,variant&2 ? 1 : 0);
            port.core->busWrite8(port.core,port.base+actor+13,drop_types[drop]);
            port.core->busWrite8(port.core,port.base+actor+14,0);
            for (unsigned f=0;f<6;f++) step(&port,0);
            if (!variant) memcpy(drop_pixels,port.pixels,sizeof port.pixels);
            else if (memcmp(drop_pixels,port.pixels,sizeof port.pixels))
                fail("Health or missile drop inherited enemy colors");
        }
    }
    free(drop_pixels);
    if (!port.core->loadState(port.core,state)) fail("Freeze fixture final restore");
    memcpy(port.pixels,pixels,sizeof port.pixels);
    free(pixels); free(state); done=1;
    puts("Frozen enemies use blue. Health and missile drops retain their own colors.");
}

void check_wide_frame(unsigned displayed_samus_x) {
    check_frozen_enemy();
    check_suit_hit();
    check_door_fade();
    unsigned icon = 0x07000000+8*(80+8), mirror = 0x07000000+8*(80+17);
    if (get(&port, 0xff9b, 1) == 4) {
        expect_counter_position();
        unsigned tile = port.core->busRead16(port.core, icon+4) & 1023;
        if ((tile != 0x9a && tile != 0x9b) ||
            port.core->busRead16(port.core, icon+2) != 220 ||
            port.core->busRead16(port.core, mirror+2) != (228 | 0x1000) ||
            port.core->busRead16(port.core, mirror+4) != port.core->busRead16(port.core, icon+4))
            fail("Floating HUD Metroid differs from the original mirrored tile pair");
        icon_frames |= 1u << (tile-0x9a);
    }
    /* Before cave combat the shared input still follows the World camera. */
    if (frame < 1100) {
        equal_field(0xffca, 2);
        equal_field(0xffc8, 2);
    }
    static unsigned char previous[16];
    for (unsigned i = 0; i < 16; ++i) {
        unsigned actor = 0xc600 + 32*i;
        unsigned active = get(&port, actor, 1) == 0;
        int x = (uint8_t)(get(&port, actor+2, 1) + 40);
        if (active && !previous[i]) {
            if (x < 16) ++spawn_left;
            if (x >= 232) ++spawn_right;
        }
        previous[i] = active;
    }
    for (unsigned i = 0; i < 40; ++i) {
        unsigned a = 0x07000000 + 8*i;
        unsigned x = port.core->busRead16(port.core, a+2) & 511;
        unsigned tile = port.core->busRead16(port.core, a+4) & 1023;
        if (port.core->busRead16(port.core, a) & 512) continue;
        if (tile == 0x7e && x < 240 && x > farthest_shot) farthest_shot = x;
        /* Area enemy graphics occupy the second half of the sprite atlas. */
        if (tile >= 0xa0 && tile < 0xf0) {
            if (x < 8 || x > 504) ++drawn_left;
            if (x >= 232 && x < 240) ++drawn_right;
        }
    }
    if (get(&port, 0xd00e, 1)) return;

    int cx = get(&port, 0xffca, 2), cy = get(&port, 0xffc8, 2);
    cx += (int8_t)(get(&port, 0xff43, 1) - (cx-80));
    cy += (int8_t)(get(&port, 0xff42, 1) - (cy-72));
    const unsigned char *map = cartridge + 0x4000*get(&port, 0xd058, 1);
    unsigned flags = map[512 + ((cy >> 8) & 15)*16 + ((cx >> 8) & 15)];
    int x0 = cx & 255, y0 = cy & 255;
    int shift = 0;
    int player_x = 120+(int8_t)(displayed_samus_x+8-cx);
    if ((flags&2) && x0<120 && player_x>32) {
        shift=120-x0;
        if (shift>player_x-32) shift=player_x-32;
    }
    if ((flags&1) && x0>136 && player_x<208) {
        shift=136-x0;
        if (shift<player_x-208) shift=player_x-208;
    }
    if ((flags&4) && y0<80) cy+=80-y0;
    if ((flags&8) && y0>176) cy-=y0-176;
    for (int y = 0; y < 160; y += 8) {
        for (int x = 0; x < 240; x += 8) {
            if (x+shift >= 34 && x+shift < 206 && y>=16 && y<144) continue;
            unsigned px = (cx+shift+x-120) & 4095, py = (cy+y-80) & 4095;
            unsigned source = px;
            int local = x0+shift+x-120;
            if ((flags&2) && local<0) source=(cx&0xf00)+(px&15);
            if ((flags&1) && local>=256) source=(cx&0xf00)+240+(px&15);
            unsigned screen = (py >> 8)*16 + (source >> 8);
            unsigned ptr = map[2*screen] | (map[2*screen+1] << 8);
            if (ptr < 0x4000 || ptr > 0x7f00) continue;
            unsigned block = map[ptr-0x4000+(py&240)+((source&255)>>4)];
            unsigned expected = get(&port, 0xda00+4*block+((py&8)>>2)+((px&8)>>3), 1);
            unsigned addr = 2*((py&248)*4+((px&255)>>3));
            unsigned tile = port.core->busRead16(port.core,0x0600f000+addr) & 511;
            if (tile == 400) tile = port.core->busRead16(port.core,0x0600e000+addr);
            if ((tile & 255) != expected) fail("Wide terrain differs from the World room layout");
            checked++;
        }
    }
}

/* Seed a projectile above the ship. The caller disables terrain collision
   to isolate the viewport limits. The game handles movement, OAM and expiry. */
static void check_clear_shot(unsigned type, unsigned direction) {
    unsigned x = 120, y = 33;
    unsigned slot = port.base + 0xdd00;
    uint8_t seed[] = {type, direction, y+8+get(&port, 0xc205, 1),
                      x-32+get(&port, 0xc206, 1), 0, 0};
    for (unsigned i = 0; i < sizeof seed; ++i)
        port.core->busWrite8(port.core, slot+i, seed[i]);
    int nearest = 240;
    unsigned tile = type == 8 ? 0x98 : 0x7e;
    if (direction >= 4) ++tile;
    for (unsigned f = 0; f < 120; ++f) {
        step(&port, 0);
        for (unsigned i = 0; i < 40; ++i) {
            unsigned obj = 0x07000000+8*i;
            unsigned attr = port.core->busRead16(port.core, obj);
            if (attr & 512 || (port.core->busRead16(port.core, obj+4) & 1023) != tile) continue;
            int sx = port.core->busRead16(port.core, obj+2) & 511;
            int sy = attr & 255;
            if (sx >= 256) sx -= 512;
            if (sy >= 192) sy -= 256;
            int distance = direction == 1 ? 239-sx : direction == 2 ? sx+7 : direction == 4 ? sy+7 : 159-sy;
            if (distance < nearest) nearest = distance;
        }
    }
    if (nearest > 6 || get(&port, 0xdd00, 1) != 255) {
        fprintf(stderr, "Shot type %u direction %u ended %d px from the edge\n",type,direction,nearest);
        fail("Shot failed to reach the edge and expire");
    }
}

static int player_aim_frame(void) {
    for (unsigned i = 0; i < 40; ++i) {
        unsigned obj = 0x07000000+8*i;
        unsigned attr = port.core->busRead16(port.core, obj);
        if (!(attr & 512) && (port.core->busRead16(port.core, obj+4) & 1023) == 512)
            return get(&port, 0xfe02+4*i, 1);
    }
    return -1;
}

/* Reverse across the landing site while jumping and firing. A missed scanout
   lets World advance one gameplay tick ahead of the native display. */
static void check_ship_firing(void) {
    boot_to_ship(&world);
    boot_to_ship(&port);
    both(64);
    unsigned shots = 0;
    for (unsigned i = 0; i < 240; i++) {
        unsigned keys = i % 160 < 80 ? 16 : 32;
        if (i % 64 < 28) keys |= 1;
        if (i % 8 == 0) keys |= 2;
        unsigned was_empty = get(&port, 0xdd00, 1) == 255;
        both(keys);
        if (was_empty && get(&port, 0xdd00, 1) != 255) ++shots;
        if (get(&world, 0xff97, 1) != get(&port, 0xff97, 1)) {
            fprintf(stderr, "Gunship firing route, display frame %u\n", i+1);
            fail("Native gameplay fell out of sync with World");
        }
    }
    if (shots < 2) fail("Missing repeated beam fire near the ship");
}

static void check_trigger(unsigned left, unsigned down, unsigned missile) {
    boot_to_ship(&port);
    step(&port, 64);
    /* Leave room to run left before reaching the gunship wall. */
    if (left) for (unsigned i = 0; i < 44; ++i) step(&port, 16);
    for (unsigned i = 0; i < 12; ++i) step(&port, left ? 32 : 16);
    for (unsigned i = 0; i < 12; ++i) step(&port, 0);
    if (missile) {
        step(&port, 4);
        for (unsigned i = 0; i < 8; ++i) step(&port, 0);
    }
    /* Leave terrain out of this range check. Inputs, fire rate, missile
       accounting, projectile allocation and rendering run normally. */
    port.core->busWrite8(port.core, port.base+0xd08a, 0);
    unsigned keys = 512 | (down ? 128 : 0);
    step(&port, 512);
    step(&port, 512|128);
    step(&port, down ? keys : 512|64);
    for (unsigned i = 0; i < 3; ++i) step(&port, 512);
    unsigned standing = 6*(left+2*(down+2*missile));
    if (get(&port, 0xd020, 1) != 0 || player_aim_frame() != (int)standing)
        fail("L did not select the standing diagonal pose");
    if (down) {
        /* Standing 64x64 body OBJ. Cavern pixels used to show through the
           four collar pixels and the lower seam when the cuff rotated. */
        static const int seam[][2] = {{1,-7}, {2,-7}, {3,-7}, {4,-7}, {1,-1}};
        for (unsigned i = 0; i < sizeof seam / sizeof *seam; i++) {
            unsigned x = 32 + (left ? -seam[i][0] : seam[i][0]), y = 32 + seam[i][1];
            unsigned tile = 512 + 8*(y/8) + x/8;
            unsigned row = port.core->busRead32(port.core, 0x06010000 + 32*tile + 4*(y%8));
            unsigned ink = (row >> (4*(x%8))) & 15;
            if (ink < 1 || ink > 3) fail("Downward aim exposed a gap in Samus's armor");
        }
    }
    unsigned slot = missile ? 0xdd20 : 0xdd00;
    unsigned ammo = get(&port, 0xd086, 1);
    step(&port, 512|2);
    for (unsigned i = 0; i < 3; ++i) step(&port, 512);
    if (get(&port, slot, 1) != missile*8 || get(&port, slot+6, 1) != 1+down)
        fail("Incorrect diagonal shot allocation");
    int x = get(&port, slot+3, 1), y = get(&port, slot+2, 1);
    unsigned drawn = 0;
    for (unsigned i = 0; i < 15; ++i) {
        step(&port, 0);
        for (unsigned j = 0; j < 40; ++j) {
            unsigned obj = 0x07000000+8*j;
            unsigned tile = port.core->busRead16(port.core, obj+4) & 1023;
            if (!(port.core->busRead16(port.core, obj) & 512) && tile == 576+missile)
                drawn = 1;
        }
    }
    int dx = (int8_t)(get(&port, slot+3, 1)-x)*(left ? -1 : 1);
    int dy = (int8_t)(get(&port, slot+2, 1)-y)*(down ? 1 : -1);
    if (!drawn || dx < 3 || dy < 3 || dx-dy > 1 || dy-dx > 1 || player_aim_frame() >= 0)
        fail("Shot failed to maintain a 45-degree trajectory after releasing L");
    unsigned remaining = (ammo & 15) ? ammo-1 : ammo-7; /* packed BCD */
    if (missile && get(&port, 0xd086, 1) != remaining)
        fail("Diagonal missile ammunition differs");

    for (unsigned i = 0; i < 4; ++i) step(&port, 512);
    if (player_aim_frame() != (int)(6*(left+4*missile)))
        fail("Pressing L again did not restore upward aim");

    unsigned run_frames = 0;
    for (unsigned i = 0; i < 34; ++i) {
        step(&port, keys | (left ? 32 : 16));
        int phase = player_aim_frame() - (int)standing;
        if (phase >= 1 && phase <= 3) run_frames |= 1u << phase;
    }
    if (run_frames != 14) {
        fprintf(stderr,"left=%u down=%u missile=%u phases=%u pose=%u frame=%d\n",
                left,down,missile,run_frames,get(&port,0xd020,1),player_aim_frame());
        fail("Missing diagonal run animation");
    }
    for (unsigned i = 0; i < 7; ++i) step(&port, keys|1);
    if (player_aim_frame() != (int)standing+4) fail("Missing airborne diagonal pose");
}

/* Equip each beam in a ship fixture and fire using normal input. Wave and
   Spazer keep their transverse movement, Plasma keeps its three segments. */
static void check_aim_beams(void) {
    for (unsigned weapon = 1; weapon <= 4; ++weapon) {
        boot_to_ship(&port);
        step(&port, 64);
        for (unsigned i = 0; i < 10; ++i) step(&port, 16);
        for (unsigned i = 0; i < 10; ++i) step(&port, 0);
        step(&port, 128);
        for (unsigned i = 0; i < 5; ++i) step(&port, 512);
        if (player_aim_frame() != 5) fail("Missing crouched diagonal aim");
        port.core->busWrite8(port.core, port.base+0xd04d, weapon);
        port.core->busWrite8(port.core, port.base+0xd055, weapon);
        port.core->busWrite8(port.core, port.base+0xd08a, 0);
        step(&port, 514);
        unsigned count = weapon >= 3 ? 3 : 1;
        int x[3], y[3];
        for (unsigned i = 0; i < count; ++i) {
            unsigned slot = 0xdd00+16*i;
            if (get(&port, slot, 1) != weapon || get(&port, slot+6, 1) != 1)
                fail("Upgraded beam lost a diagonal projectile");
            x[i] = get(&port, slot+3, 1);
            y[i] = get(&port, slot+2, 1);
        }
        for (unsigned f = 0; f < 16; ++f) step(&port, 0);
        for (unsigned i = 0; i < count; ++i) {
            unsigned slot = 0xdd00+16*i;
            if ((int8_t)(get(&port, slot+3, 1)-x[i]) < 8 ||
                (int8_t)(y[i]-get(&port, slot+2, 1)) < 8)
                fail("Upgraded beam lost its firing angle");
        }
    }
}

static void hold_keys(unsigned keys, unsigned frames) {
    for (unsigned i = 0; i < frames; ++i) step(&port, keys);
}

static unsigned map_ink(unsigned x, unsigned y) {
    unsigned tile = (y/8)*30 + x/8;
    unsigned row = port.core->busRead32(port.core, 0x06008000 + 32*tile + 4*(y%8));
    return (row >> (4*(x%8))) & 15;
}

/* Compare the static header, legend and footer on every displayed frame,
   including frames spent drawing while a direction or trigger is held. */
static unsigned map_chrome_hash(void) {
    unsigned hash = 2166136261u;
    for (unsigned y = 0; y < 160; y++)
        for (unsigned x = 0; x < 240; x++)
            if ((y < 15 && (x < 84 || x >= 145)) || (x >= 146 && y >= 24 && y < 98) || y >= 146)
                hash = (hash ^ port.pixels[256*y+x])*16777619u;
    return hash;
}

static void expect_pause_rules(void) {
    for (unsigned x=0;x<240;x++)
        if (map_ink(x,19)!=3 || map_ink(x,146)!=3)
            fail("Pause header or footer rule has a gap");
}

/* Read the digits back from the displayed map tile data. */
static void expect_map_digit(unsigned x, unsigned y, unsigned digit, unsigned ink) {
    static const unsigned char glyphs[][5]={
        {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{34,65,73,73,54},
        {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
        {54,73,73,73,54},{6,73,73,41,30}
    };
    for (unsigned col=0;col<5;col++) for (unsigned row=0;row<7;row++)
        if ((map_ink(x+col,y+row)==ink)!=((glyphs[digit][col]>>row)&1))
            fail("Incorrect digit on the pause map");
}

/* Inspect every scanout, including the ones spent drawing the next page. */
static void check_page_flip(unsigned key,unsigned x,unsigned y,unsigned w,unsigned h) {
    unsigned before=displayed_hash(x,y,w,h), frames[10];
    for (unsigned i=0;i<10;i++) {
        step(&port,i==0 ? key : 0);
        frames[i]=displayed_hash(x,y,w,h);
    }
    unsigned after=frames[9];
    if (after==before) fail("Pause page did not change");
    unsigned switched=0;
    for (unsigned i=0;i<10;i++) {
        if (frames[i]==after) switched=1;
        else if (switched || frames[i]!=before) fail("Split or flickering pause page");
    }
}

static unsigned minimap_ink(unsigned x,unsigned y) {
    unsigned tile=440+4*(y/8)+x/8;
    unsigned packed=port.core->busRead8(port.core,0x06010000+32*tile+4*(y%8)+(x%8)/2);
    return (packed>>(4*(x&1)))&15;
}

static void expect_minimap(unsigned visited) {
    unsigned marker=0x07000000+8*104, map=marker+8;
    expect_counter_position();
    static const unsigned palette[]={0x0000,0x5400,0x7d4a,0x5400,0x2bea,0x7fff};
    for (unsigned i=0;i<sizeof palette/sizeof palette[0];i++)
        if (port.core->busRead16(port.core,0x05000290+2*i)!=palette[i])
            fail("Minimap palette differs from the pause map colors");
    if (port.core->busRead16(port.core,map)!=2 ||
        port.core->busRead16(port.core,map+2)!=(206|(2u<<14)) ||
        port.core->busRead16(port.core,map+4)!=(440|(4u<<12)))
        fail("Incorrect minimap placement");
    for (unsigned y=0;y<32;y++) for (unsigned x=0;x<32;x++) {
        if (y>=24) {
            if (minimap_ink(x,y)) fail("Minimap exceeds 32x24");
            continue;
        }
        unsigned cell=x/8+4*(y/8);
        if (!(visited&(1u<<cell))) {
            unsigned rim=x%8==0 || x%8==7 || y%8==0 || y%8==7;
            if (minimap_ink(x,y)!=(rim ? 9 : 8)) fail("Incorrect unexplored minimap tile");
        } else if (x%8==4 && y%8==4 && minimap_ink(x,y)!=10)
            fail("Incorrect surveyed room fill");
    }
    if (minimap_ink(15,11)!=((visited&(1<<6)) ? 10 : 11) ||
        minimap_ink(16,11)!=((visited&(1<<6)) ? 10 : 9))
        fail("Incorrect seam between surveyed rooms");
    if ((visited&(1<<7)) && (minimap_ink(23,11)!=12 || minimap_ink(23,9)!=11 ||
                            minimap_ink(24,11)!=12 || minimap_ink(24,9)!=11))
        fail("Missing surveyed door into the fourth minimap column");
    if (port.core->busRead16(port.core,marker+2)!=214 ||
        port.core->busRead16(port.core,marker+4)!=(456|(4u<<12)))
        fail("Incorrect locator placement");
    for (unsigned y=0;y<8;y++)
        if (port.core->busRead32(port.core,0x06010000+456*32+4*y)!=0xddddddddu)
            fail("Locator must fill the entire room tile");
}

/* Stop before the ship fixture's landing wait, which counts as play time. */
static void boot_to_first_play_frame(void) {
    port.core->reset(port.core);
    for (unsigned i=0;i<600;i++) {
        step(&port,0);
        if (get(&port,0xff9b,1)==1 && get(&port,0xff97,1)==166) break;
    }
    step(&port,8);
    for (unsigned i=0;i<600 && get(&port,0xff9b,1)!=4;i++) step(&port,0);
    if (get(&port,0xff9b,1)!=4) fail("Saved file did not enter gameplay");
}

/* Read the locator from the map legend, then compare its opaque pixels
   with the native-resolution samples in the equipped Suit Status portrait. */
static void check_sector_helmet(void) {
    unsigned icon[9][9], visor=0, shell=0;
    for (unsigned y=0;y<9;y++) for (unsigned x=0;x<9;x++) {
        unsigned ink=map_ink(153+x,53+y);
        icon[y][x]=ink;
        visor+=ink==11;
        shell+=ink==15;
    }
    if (!visor || !shell || icon[0][0]!=1 || icon[8][8]!=1) fail("Incorrect helmet silhouette");
    check_page_flip(2,0,0,240,160);
    unsigned top=(get(&port,0xd045,1)&64) ? 0 : 1;
    for (unsigned y=0;y<9;y++) for (unsigned x=0;x<9;x++)
        if (icon[y][x]!=1 && icon[y][x]!=map_ink(91+2*(8+x),33+2*(top+y)))
            fail("Sector helmet differs from the equipped Samus portrait");
    check_page_flip(2,0,0,240,160);
    hold_keys(0,30);
}

static void check_map_controls(void) {
    boot_to_ship(&port);
    unsigned last=0, switches=0, since=0;
    for (unsigned i=0;i<25;i++) {
        hold_keys(0,1);
        unsigned y=port.core->busRead16(port.core,0x07000000+8*104);
        if (y!=10 && y!=0x200) fail("Incorrect minimap locator position");
        if (i && y!=last) {
            if (switches && i-since!=8) fail("Incorrect locator blink period");
            switches++;
            since=i;
        }
        last=y;
    }
    if (switches<2) fail("Minimap locator did not blink");
    expect_minimap(1<<5);
    color_t sky[48][60];
    for (unsigned y=0; y<48; y++)
        for (unsigned x=0; x<60; x++)
            sky[y][x]=port.pixels[256*(22+y)+178+x];
    /* Include Samus at the floor-clamped camera offset and the old
       cartridge HUD area. Both must stay in place until the map is ready. */
    check_page_flip(8,0,28,240,132);
    if (get(&port, 0xff9b, 1) != 8 || port.core->busRead16(port.core, 0x04000000) != 256)
        fail("Start did not open the map at the ship");
    expect_pause_rules();
    for (unsigned row=0;row<5;row++)
        for (unsigned x=132;x<240;x++)
            if (map_ink(x,20+row)!=1 || map_ink(x,42+row)!=1 || map_ink(x,48+row)!=1)
                fail("Incorrect padding around the tank counts");
    /* The pause UI has its own CGA palette. The equipped suit keeps its
       original colors in the same bank, including the green visor. */
    const unsigned pause_colors[16]={0,0,0x2afe,0x5400,0x7d4a,0x1d59,0x2bea,0x7fff,
                                     0x2bff,0x295f,0x2261,0x3be8,0x56b5,0x188d,0x164,0x253a};
    for (unsigned i=1;i<16;i++)
        if (port.core->busRead16(port.core,0x050001e0+2*i)!=pause_colors[i])
            fail("Incorrect pause UI or suit palette");
    /* Match the surveyed screen to World blocks and the live tile definitions.
       Check every pixel outside it for leaks from terrain or spawn markers. */
    unsigned bank=get(&port,0xd058,1);
    unsigned sx=(get(&port,0xffc2,1)+8)&255, sy=(get(&port,0xffc0,1)+10)&255;
    unsigned ship=(get(&port,0xffc1,1)&15)*16+(get(&port,0xffc3,1)&15);
    const uint8_t *layout=cartridge+bank*0x4000;
    unsigned ptr=layout[ship*2] | layout[ship*2+1]<<8;
    unsigned solid=get(&port,0xd056,1);
    for (unsigned y=25;y<137;y++) for (unsigned x=10;x<122;x++) {
        unsigned ink=map_ink(x,y);
        if (x>=58 && x<74 && y>=73 && y<89) {
            unsigned col=x-58, row=y-73;
            unsigned block=layout[ptr-0x4000+16*row+col];
            unsigned walls=0;
            for (unsigned i=0;i<4;i++) walls+=get(&port,0xda00+4*block+i,1)<solid;
            unsigned ink_expected=walls==4 ? 1 : walls ? 12 : 4;
            int mx=sx/16<4 ? 0 : sx/16>11 ? 7 : sx/16-4;
            int my=sy/16<4 ? 0 : sy/16>11 ? 7 : sy/16-4;
            int hx=(int)col-mx, hy=(int)row-my;
            if (hx>=0 && hx<9 && hy>=0 && hy<9) {
                unsigned helmet=map_ink(153+hx,53+hy);
                if (helmet!=1) ink_expected=helmet;
            }
            if (ink!=ink_expected) fail("Incorrect landing room terrain");
        } else if (ink!=1 && ink!=2 && ink!=6) fail("Local map revealed an unvisited screen");
    }
    expect_map_digit(216,25,0,7);
    expect_map_digit(216,35,0,7);
    hold_keys(2,3); hold_keys(0,8);
    expect_pause_rules();
    if (map_ink(154,45)!=12) fail("Empty upgrade list missing");
    hold_keys(2,3); hold_keys(0,8);
    unsigned common_icons[9][9];
    for (unsigned y=0;y<9;y++) for (unsigned x=0;x<9;x++) common_icons[y][x]=map_ink(153+x,53+y);
    if (map_ink(155,76)!=1 || map_ink(157,76)!=6 || map_ink(157,78)!=6)
        fail("Collected marker is not a solid green circle");
    for (unsigned y=20;y<146;y++) for (unsigned x=1;x<131;x++)
        if ((x<58 || x>=74 || y<73 || y>=89) && map_ink(x,y)!=1)
            fail("Background grid remains on Room Map");
    unsigned room_palette[16];
    for (unsigned i=1;i<16;i++) room_palette[i]=port.core->busRead16(port.core,0x050001e0+2*i);
    unsigned room_view=displayed_hash(0,0,240,160);
    hold_keys(1,3); hold_keys(0,6);
    if (displayed_hash(0,0,240,160)!=room_view) fail("A changed the map style");
    check_page_flip(4,0,0,240,160);
    for (unsigned i=1;i<16;i++)
        if (port.core->busRead16(port.core,0x050001e0+2*i)!=room_palette[i])
            fail("Sector Map differs from the Advance survey palette");
    for (unsigned row=0;row<9;row++) for (unsigned col=0;col<9;col++)
        if (map_ink(153+col,53+row)!=common_icons[row][col]) fail("Samus legends differ between maps");
    for (unsigned y=19;y<=146;y++)
        if (map_ink(0,y)!=3 || map_ink(131,y)!=3) fail("Missing common map frame");
    check_sector_helmet();
    unsigned x = 67;
    unsigned y = 80;
    for (unsigned row=0;row<16;row++) for (unsigned col=0;col<16;col++) {
        unsigned px=3+8*col, py=16+8*row;
        if (py+3>=20 && (px!=x || py!=y) && map_ink(px+3,py+3)!=1)
            fail("Sector map revealed an unvisited block or marker");
    }
    for (unsigned row=0;row<9;row++) for (unsigned col=0;col<9;col++) {
        unsigned ink=map_ink(153+col,53+row);
        if (ink!=1 && map_ink(x-1+col,y-1+row)!=ink) fail("Map locator differs from its legend");
    }
    if (map_ink(x+3,y+1)!=15 || map_ink(x-1,y-1)==6) fail("Incorrect Samus locator");
    unsigned chrome=map_chrome_hash();
    unsigned sector_pixels=displayed_hash(3,16,128,128);
    hold_keys(16,3); hold_keys(0,12);
    if (displayed_hash(3,16,128,128)==sector_pixels) fail("Sector Map did not pan left");
    if (map_chrome_hash()!=chrome) fail("Chrome moved during pan");
    hold_keys(32,3); hold_keys(0,12);
    if (displayed_hash(3,16,128,128)!=sector_pixels) fail("Sector Map did not pan back");
    check_page_flip(4,0,0,240,160);
    unsigned terrain=displayed_hash(10,25,112,112);
    hold_keys(16,3); hold_keys(0,12);
    if (displayed_hash(10,25,112,112)==terrain) fail("Room Map did not pan");
    hold_keys(32,3); hold_keys(0,12);
    if (displayed_hash(10,25,112,112)!=terrain) fail("Room Map did not pan back");
    check_page_flip(4,0,0,240,160);
    hold_keys(256, 3);
    hold_keys(0, 4);
    if (map_ink(x+3, y+1) == 15) fail("R did not advance sector");
    hold_keys(512, 3);
    hold_keys(0, 4);
    if (map_ink(x+3, y+1) != 15) fail("L did not restore sector");
    unsigned stable = map_chrome_hash();
    const unsigned navigation[] = {16, 0, 256, 0, 512, 0, 32, 0};
    for (unsigned i = 0; i < sizeof navigation / sizeof navigation[0]; i++) {
        for (unsigned j = 0; j < 14; j++) {
            step(&port, navigation[i]);
            if (map_chrome_hash() != stable) fail("Pause map flickered during navigation");
        }
    }
    hold_keys(8, 3);
    hold_keys(0, 5);
    if (get(&port, 0xff9b, 1) != 4 || port.core->busRead16(port.core, 0x04000000) == 256)
        fail("Start did not resume gameplay");
    for (unsigned y=0; y<48; y++)
        for (unsigned x=0; x<60; x++)
            if (!(y<14 && x>=32) && sky[y][x]!=port.pixels[256*(22+y)+178+x])
                fail("Landing sky changed across map open and resume");

    hold_keys(8,3); hold_keys(0,6);
    if (map_ink(132,135)==6) fail("Destination label before crossing");
    hold_keys(4,16); hold_keys(0,5); /* Select leaves the minimap visible. */
    hold_keys(8,3); hold_keys(0,6);
    expect_minimap(1<<5);
    step(&port, 64);
    hold_keys(16, 25);
    hold_keys(0, 8);
    port.core->busWrite8(port.core, port.base+0xd04d, 1);
    port.core->busWrite8(port.core, port.base+0xd055, 1);
    unsigned ammo = get(&port, 0xd086, 1);
    hold_keys(256|512|2, 4);
    if (get(&port, 0xd04d, 1) != 8 || get(&port, 0xdd20, 1) != 8 ||
        get(&port, 0xdd26, 1) != 1 || get(&port, 0xd086, 1) != (ammo&15 ? ammo-1 : ammo-7))
        fail("R+L+B did not fire a diagonal missile");
    hold_keys(0, 3);
    if (get(&port, 0xd04d, 1) != 1) fail("Releasing R did not restore Ice Beam");
    step(&port, 4);
    hold_keys(256, 3);
    hold_keys(0, 3);
    if (get(&port, 0xd04d, 1) != 8) fail("Releasing R changed a latched missile selection");

    /* Save partway through a 256-frame block so dropping either clock byte
       changes the digits on cold boot. */
    unsigned initial_blocks=get(&port,0xd0a2,1);
    for (unsigned i=0;i<300 && get(&port,0xd0a2,1)==initial_blocks;i++) step(&port,0);
    if (get(&port,0xd0a2,1)==initial_blocks) fail("Play clock did not advance");
    hold_keys(0,150);
    port.core->busWrite8(port.core,port.base+0xd099,0x12);
    port.core->busWrite8(port.core,port.base+0xd098,0x48);
    port.core->busWrite8(port.core,port.base+0xd0a2,7);
    port.core->busWrite8(port.core, port.base+0xff9b, 9);
    hold_keys(0, 8);
    unsigned battery = 0x0e002000;
    unsigned cell = ((get(&port,0xffc1,1)&15)<<4) | (get(&port,0xffc3,1)&15);
    unsigned sector = get(&port, 0xd058, 1)-9;
    unsigned visited = battery+4+sector*32+cell/8;
    if (port.core->busRead8(port.core, battery) != 'M' ||
        !(port.core->busRead8(port.core, visited) & (1u<<(cell%8))) ||
        port.core->busRead8(port.core, battery+256) == 'M')
        fail("Survey did not save to the selected file");
    /* An isolated visited screen in the saved sector must survive a cold boot. */
    port.core->busWrite8(port.core, battery+4+sector*32, 1);
    port.core->busWrite8(port.core, battery+4, 6); /* sector 1 tanks at 01 and 02 */
    port.core->busWrite8(port.core,battery+4+32+0x17/8,1u<<(0x17%8));
    port.core->busWrite8(port.core,0x0e00112c,2); /* two missile rooms share this pickup */
    port.core->busWrite8(port.core, battery+3, port.core->busRead8(port.core,battery+3) & 0x7f);
    boot_to_first_play_frame();
    hold_keys(0,8); expect_minimap(1<<5);
    port.core->busWrite8(port.core, port.base+0xc900+0x67-64, 2);
    port.core->busWrite8(port.core, port.base+0xc940, 2); /* sector 2 Metroid */
    hold_keys(8, 4);
    hold_keys(0, 6);
    hold_keys(4,3); hold_keys(0,5);
    expect_map_digit(187,7,1,8); expect_map_digit(193,7,2,8);
    expect_map_digit(205,7,4,8); expect_map_digit(211,7,8,8);
    expect_map_digit(223,7,3,8); expect_map_digit(229,7,2,8);
    expect_map_digit(216,25,1,7); expect_map_digit(228,25,6,7);
    expect_map_digit(216,35,1,7); expect_map_digit(228,35,2,7); expect_map_digit(234,35,2,7);
    if (get(&port, 0xff9b, 1) != 8 || map_ink(70, 81) != 15)
        fail("Cold boot did not restore exploration");
    hold_keys(256, 4);
    hold_keys(0, 5);
    if (map_ink(70, 81) != 8 || map_ink(70, 83) != 4 || map_ink(157, 78) != 6)
        fail("Missing unclaimed or collected item marker");
    hold_keys(256, 4);
    hold_keys(0, 5);
    if (map_ink(68, 81) != 9) fail("Missing defeated Metroid marker");
    hold_keys(4,3); hold_keys(0,6);
    hold_keys(8,3); hold_keys(0,6);
    expect_minimap(1<<5);
    puts("Map controls, three marker types and survey persistence passed. R restored the equipped beam.");
}

/* Track the original vegetation beside the ship as the camera moves. */
static void align_landing_animation(void) {
    for (unsigned i=0;i<180;i++) {
        if ((get(&port,0xff97,1)&127)==6) return;
        step(&port,0);
    }
    fail("Landing animation clock stopped");
}

static void check_landing_parallax(void) {
    boot_to_ship(&port);
    step(&port, 64);
    step(&port, 16);
    /* Compare the two camera positions at the same ambient animation phase. */
    align_landing_animation();
    unsigned start = get(&port, 0xffca, 2);
    color_t grass[24][32], sky[73][50];
    unsigned lit = 0, plant_tiles = 0, stars = 0;
    for (unsigned n=0; n<5; n++) {
        for (unsigned y=0; y<8; y++) {
            unsigned row=port.core->busRead32(port.core,0x06000000+32*(401+n)+4*y);
            for (unsigned x=0; x<8; x++) {
                unsigned shade=(source_star[n][y]>>(2*x))&3;
                if (((row>>(4*x))&15)!=(shade ? shade+1 : 0))
                    fail("Landing star differs from original title artwork");
            }
        }
    }
    for (unsigned y=36; y<102; y++)
        for (unsigned x=175; x<240; x++)
            stars += !!(port.pixels[256*y+x] & M_COLOR_WHITE);
    for (unsigned y=0; y<73; y++)
        for (unsigned x=0; x<50; x++)
            sky[y][x]=port.pixels[256*(36+y)+185+x] & M_COLOR_WHITE;
    if (stars<4) fail("Stars missing from the rendered landing sky");
    unsigned ground=0;
    for (unsigned x=0;x<240;x++)
        ground+=!!(port.pixels[256*159+x]&M_COLOR_WHITE);
    if (ground<80) fail("Missing landing terrain on the bottom scanline");
    color_t leaves[3];
    for (unsigned i=0; i<3; i++)
        leaves[i]=mColorFrom555(port.core->busRead16(port.core,0x05000000+32*3+2*(i+2)));
    for (unsigned y=0; y<24; y++)
        for (unsigned x=0; x<32; x++) {
            color_t pixel=port.pixels[256*(120+y)+204+x] & M_COLOR_WHITE;
            grass[y][x]=(pixel==leaves[0] || pixel==leaves[1] || pixel==leaves[2]) ? pixel : 0;
            lit += grass[y][x] != 0;
        }
    for (unsigned i=0; i<1024; i++) {
        unsigned tile = port.core->busRead16(port.core,0x0600d800+2*i)&1023;
        if (tile && (tile < 400 || tile > 405)) fail("Unexpected far sky tile");
        unsigned mid=port.core->busRead16(port.core,0x06003800+2*i)&1023;
        if (mid==0xe4 || mid==0xe5) plant_tiles++;
        else if (mid!=400) fail("Unexpected vegetation tile");
    }
    if (!lit || !plant_tiles) fail("Missing original landing vegetation");
    /* The HUD and native room must both retain their opaque blank tile.
       The combined foreground resolves the border before opening the sky. */
    if (port.core->busRead32(port.core,0x06000000+255*32) != 0x11111111 ||
        (port.core->busRead16(port.core,0x0400000a)>>8) != 29)
        fail("Parallax overwrote the cartridge window or blank terrain graphics");
    unsigned border = 0;
    while (border < 1024 &&
           (port.core->busRead16(port.core,0x0600f000+2*border) & 1023) != 255)
        border++;
    if (border == 1024) fail("Missing open terrain on the ship border");
    unsigned stale_addr = 0x0600e000 + 2*border;
    unsigned old_entry = port.core->busRead16(port.core,stale_addr);
    /* Seed a stale wall in the source ring underneath an empty border cell.
       Both displayed foregrounds must select the corrected copy. */
    port.core->busWrite16(port.core,stale_addr,0x101);
    step(&port,0);
    if ((port.core->busRead16(port.core,0x04000008)>>8) != 31 ||
        (port.core->busRead16(port.core,0x0400000c)>>8) != 7 ||
        port.core->busRead16(port.core,0x0600f800+2*border) != 400)
        fail("A retired terrain column leaked through open sky");
    port.core->busWrite16(port.core,stale_addr,old_entry);
    hold_keys(16, 54);
    align_landing_animation();
    unsigned delta = get(&port, 0xffca, 2)-start;
    if (delta < 100 || port.core->busRead16(port.core, 0x0400000e) != 0x1b03)
        fail("Landing parallax did not follow the camera");
    /* The initial camera can be on either phase of the two-pixel step. */
    unsigned best = 0;
    for (unsigned phase=0; phase<2; phase++) {
        unsigned shift=(delta+phase)/2, matched=0;
        for (unsigned y=0; y<24; y++)
            for (unsigned x=0; x<32; x++)
                if (grass[y][x])
                    matched += grass[y][x] ==
                        (port.pixels[256*(120+y)+204+x-shift] & M_COLOR_WHITE);
        if (matched > best) best = matched;
    }
    if (lit<200 || best!=lit) fail("Original landing vegetation did not scroll at half speed");
    best=0;
    for (unsigned phase=0; phase<4; phase++) {
        unsigned shift=(delta+phase)/4, matched=0;
        for (unsigned y=0; y<73; y++)
            for (unsigned x=0; x<50; x++)
                matched += sky[y][x]==(port.pixels[256*(36+y)+185+x-shift]&M_COLOR_WHITE);
        if (matched>best) best=matched;
    }
    if (best!=73*50) fail("Stars did not scroll independently at quarter speed");
}
/* C:81 is the bottom of the shaft in issue #1. Its closed sides enclose
   screen $4B00. The left alcove opens onto a door at its outer edge. */
static void check_shaft_camera(unsigned alcove) {
    unsigned char battery[32768];
    const unsigned char header[] = {
        1,0x23,0x45,0x67,0x89,0xab,0xcd,0xef, 0xc4,8,0xb0,1,0xc0,8,0xb0,1,
        0x20,0x6d,7,0,0x58,0x80,0x50,0x80,0x44,12,0x63,0x5d,0x63,0,0,0,
        0x99,0,0x30,0,0x30,0,1,2,8,0x47,2,0,0,0x39
    };
    memset(battery,255,sizeof battery);
    memcpy(battery,header,sizeof header);
    if (alcove) {
        const unsigned char position[] = {0x84,8,0x10,1,0xa5,8,0x52,1};
        memcpy(battery+8,position,sizeof position);
    }
    struct game *games[] = {&world,&port};
    for (unsigned i=0; i<2; ++i) {
        if (!games[i]->core->loadSave(games[i]->core,VFileMemChunk(battery,i?32768:8192)))
            fail("Could not mount shaft camera fixture");
        boot_to_game(games[i],true);
    }
    both(64);
    for (unsigned i=0; i<35; ++i) both(0);
    expect_field(0xd058,1,12);
    expect_field(0xffc2,2,alcove ? 0x110 : 0x1b0);
    expect_field(0xffc8,2,alcove ? 0x8a5 : 0x8c0);

    /* At the right wall the viewport spans local X 16..255. In the
       alcove it spans -8..231 so the full aiming sprite fits at X 32. */
    const uint8_t *map = cartridge+12*0x4000;
    unsigned ptr = map[2*0x81] | (map[2*0x81+1]<<8);
    if (ptr!=0x4b00 || map[512+0x81]!=11) fail("Unexpected World shaft boundary");
    const uint8_t *blocks = map+ptr-0x4000;
    unsigned pixels=0;
    for (unsigned y=40; y<160; y+=3) {
        unsigned wy = (alcove ? 85 : 96)+y;
        for (unsigned x=alcove ? 0 : 208; x<(alcove ? 8u : 240u); ++x) {
            unsigned wx = alcove ? x+8 : x+16;
            unsigned block = blocks[(wy&240)+(wx>>4)];
            unsigned t = get(&world,0xda00+4*block+((wy&8)>>2)+((wx&8)>>3),1);
            if (t>=0x63) continue;
            unsigned ring_x = alcove ? 248+x : wx;
            unsigned index = (wy&248)*4+(ring_x>>3);
            unsigned entry = port.core->busRead16(port.core,0x0600f800+2*index);
            if ((entry&511)!=t+256) fail("Camera fringe differs from the World wall");
            unsigned pair = port.core->busRead8(port.core,0x06000000+(t+256)*32+
                                                 (wy&7)*4+(wx&7)/2);
            unsigned ink = (pair>>(4*(wx&1)))&15;
            unsigned color = port.core->busRead16(port.core,0x05000000+32*(entry>>12)+2*ink);
            if ((port.pixels[256*y+x]&M_COLOR_WHITE)!=mColorFrom555(color))
                fail("Shaft wall pixels did not reach the display edge");
            ++pixels;
        }
    }
    if (pixels<120) fail("Too few solid shaft pixels sampled");
    for (unsigned i=0; i<64; i++) {
        both(i<32 ? 16 : 32);
        equal_field(0xffc2,2);
        equal_field(0xffc0,2);
        equal_field(0xffca,2);
    }
    port.core->busWrite8(port.core,port.base+0xd08a,0);
    check_clear_shot(0,alcove ? 1 : 2);
}

/* Start both cores at a visible lab warp. The horizontal door rebases the
   bank, and the shaft rebases both screen coordinates as well. */
static void check_scrolling_door(unsigned vertical) {
    unsigned char battery[32768];
    const unsigned char header[]={
        1,0x23,0x45,0x67,0x89,0xab,0xcd,0xef, 0x84,1,0xd7,0,0x95,1,0xb0,0,
        0xbc,0x59,8,0xbc,0x71,0x80,0x4c,0x80,0x40,13,0x75,0x75,0x75,0x6d,1,4,
        0x63,2,0x80,0,7,0,1,6,8,1,8,0x42,2,1
    };
    memset(battery,255,sizeof battery);
    memcpy(battery,header,sizeof header);
    if (vertical) {
        const unsigned char shaft[]={246,2,128,1,184,2,128,1};
        memcpy(battery+8,shaft,sizeof shaft);
    }
    struct game *games[]={&world,&port};
    for (unsigned i=0;i<2;i++) {
        struct game *g=games[i];
        if (!g->core->loadSave(g->core,VFileMemChunk(battery,i?32768:8192)))
            fail("Could not mount scrolling door fixture");
        boot_to_game(g,true);
    }
    unsigned seen=0, both_edges=0, visible_bottom=0, wall=0;
    for (unsigned i=0;i<(vertical ? 75u : 160u);i++) {
        both(vertical ? 0 : i<65 ? 16 : 32);
        expect_counter_position();
        equal_field(0xd00e,1);
        equal_field(0xffca,2);
        equal_field(0xffc8,2);
        /* Walk east through the warp, then turn around and cross west.
           Sample the outgoing wall before the final 2px/3px camera step.
           It must stay intact while World installs the destination. */
        if (!vertical) {
            if (i==14 || i==84) wall=displayed_hash(i==14 ? 215 : 3,80,16,56);
            if ((i>=15 && i<=23) || (i>=85 && i<=108)) {
                unsigned eastbound=i<=23;
                expect_field(0xd00e,1,eastbound ? 1 : 2);
                if (displayed_hash(eastbound ? 213 : 0,80,16,56)!=wall)
                    fail("Outgoing lab wall flickered during the stationary door handoff");
            }
        }
        if (!get(&world,0xd00e,1)) continue;
        seen++;
        for (unsigned x=0;x<240;x++)
            if (port.pixels[256*159+x]&M_COLOR_WHITE) {visible_bottom++;break;}
        if (port.core->busRead16(port.core,0x04000008)!=0x1f03)
            fail("Scrolling door dropped the wide foreground");
        unsigned left=0,right=0;
        for (unsigned y=36;y<135;y++) for (unsigned x=0;x<32;x++) {
            left+=!!(port.pixels[256*y+x]&M_COLOR_WHITE);
            right+=!!(port.pixels[256*y+208+x]&M_COLOR_WHITE);
        }
        if (left>100 && right>100) both_edges++;
    }
    if (seen<32 || both_edges<8 || visible_bottom<8 || get(&world,0xd00e,1))
        fail("Missing full-width terrain during the door crossing");
}
static const unsigned char ruins_save_header[] = {
        1,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,0xa8,2,0x70,2,0xa0,2,0x80,2,
        0x20,0x6d,8,0xbc,0x69,0xbc,0x57,0x80,0x47,9,0x5c,0x54,0x64,0x69,
        4,5,0x83,4,0x80,0,0x36,0,1,2,8,0x20,3,3,2,0x12
    };

static void press_pause_key(unsigned key) {
    hold_keys(key,3);
    hold_keys(0,8);
}

static void check_suit_screen(void) {
    unsigned char battery[32768];
    memset(battery,255,sizeof battery);
    memcpy(battery,ruins_save_header,sizeof ruins_save_header);
    /* Legacy survey records Ice and Wave visits; the file carries Plasma. */
    memset(battery+0x2000,0,256);
    memcpy(battery+0x2000,"M2",2);
    battery[0x2002]=2;
    /* These bytes did not belong to the play clock in older saves. */
    battery[0x20fe]=150;
    battery[0x20ff]=7;
    battery[0x2004+7*32]=3;
    const unsigned tank_flags[]={0x1027,0x1122,0x1137,0x1164,0x116a,
                                 0x1025,0x1026,0x1021,0x1022,0x112c};
    for (unsigned i=0;i<sizeof tank_flags/sizeof *tank_flags;i++) battery[tank_flags[i]]=2;
    memcpy(battery+64,ruins_save_header,sizeof ruins_save_header);
    battery[64+0x1d]=0x7f; /* All seven gear bits and all permanent pickup flags. */
    memset(battery+0x1200,2,7*64);
    battery[64+0x1e]=3; /* File 2 carries only Spazer and has no survey. */
    if (!port.core->loadSave(port.core,VFileMemChunk(battery,sizeof battery)))
        fail("Could not mount suit inventory");
    boot_to_first_play_frame();
    hold_keys(0,8);
    press_pause_key(8);
    expect_map_digit(223,7,0,8); expect_map_digit(229,7,0,8);
    boot_to_game(&port,false);
    hold_keys(0,20);
    check_page_flip(8,0,20,60,117);
    expect_map_digit(216,25,5,7); expect_map_digit(228,25,6,7);
    expect_map_digit(216,35,5,7); /* The shared expansion counts once. */
    expect_map_digit(228,35,2,7); expect_map_digit(234,35,2,7);
    check_page_flip(2,0,0,240,160);
    if (get(&port,0xff9b,1)!=8 || map_ink(72,111)!=8)
        fail("Suit page did not mark the equipped Plasma Beam");
    for (unsigned y=28;y<35;y++) for (unsigned x=212;x<238;x++)
        if (map_ink(x,y)!=1) fail("Unexpected counter beside Upgrades");
    for (unsigned y=101;y<142;y++) for (unsigned x=154;x<238;x++)
        if (map_ink(x,y)!=1) fail("Unexpected content below collected gear");
    if(map_ink(154,45)!=7 || map_ink(154,87)!=7)
        fail("Collected upgrade list did not show four rows");
    press_pause_key(64); /* Spazer is locked. */
    if (map_ink(72,111)!=8 || map_ink(72,95)==8) fail("Equipped tick followed cursor onto locked beam");
    press_pause_key(1);
    if (get(&port,0xd055,1)!=4) fail("Uncollected Spazer was equipped");
    press_pause_key(64);
    press_pause_key(1);
    if (get(&port,0xd055,1)!=2 || map_ink(72,79)!=8 || map_ink(72,111)==8) fail("Wave Beam or its equipped tick was lost");
    step(&port,64);
    step(&port,1); /* Tap equip on the frame immediately after moving to Ice. */
    hold_keys(0,8);
    if (get(&port,0xd04d,1)!=1 || map_ink(72,63)!=8)
        fail("Ice Beam was not equipped");
    for(unsigned i=0;i<32;i++)
        if(get(&port,0x87e0+i,1)!=cartridge[6*0x4000+0x40+i])
            fail("Equipped Ice Beam graphics differ");
    press_pause_key(2); /* Return to the same map, then directly resume from suit. */
    if (map_ink(72,63)==8) fail("Suit page did not return to map");
    press_pause_key(2);
    press_pause_key(8);
    hold_keys(2,2);
    if (get(&port,0xdd20,1)!=1 && get(&port,0xdd10,1)!=1 && get(&port,0xdd00,1)!=1)
        fail("Equipped Ice Beam did not fire");
    hold_keys(256,4);
    if(get(&port,0xd04d,1)!=8) fail("Missile override failed");
    hold_keys(0,4);
    if(get(&port,0xd04d,1)!=1) fail("Missile release lost equipped beam");
    port.core->busWrite8(port.core,port.base+0xff9b,9);
    hold_keys(0,12);
    if(port.core->busRead8(port.core,0x0e002003)!=23)
        fail("Saved beam collection differs");
    boot_to_game(&port,false);
    if(get(&port,0xd055,1)!=1) fail("Equipped beam did not survive reload");
    hold_keys(0,20);
    press_pause_key(8); press_pause_key(2);
    press_pause_key(64); press_pause_key(1);
    if(get(&port,0xd04d,1)!=0) fail("Power Beam could not be restored");
    press_pause_key(64); press_pause_key(1);
    if(get(&port,0xd04d,1)!=4) fail("Previous Plasma Beam was lost on reload");
    port.core->reset(port.core);
    for (unsigned i=0;i<600;i++) {
        step(&port,0);
        if(get(&port,0xff9b,1)==1 && get(&port,0xff97,1)==166) break;
    }
    press_pause_key(16); press_pause_key(8);
    for (unsigned i=0;i<600 && get(&port,0xff9b,1)!=4;i++) step(&port,0);
    hold_keys(0,20);
    if(get(&port,0xd0a3,1)!=1 || get(&port,0xd055,1)!=3) fail("File 2 did not load");
    press_pause_key(8);
    hold_keys(0,30);
    expect_map_digit(216,25,6,7);
    expect_map_digit(210,35,2,7); expect_map_digit(216,35,2,7);
    press_pause_key(1);
    check_sector_helmet(); /* File 2 wears Varia. */
    press_pause_key(2);
    press_pause_key(128); press_pause_key(1);
    if(map_ink(154,129)!=7) fail("Final upgrade row missing");
    if(get(&port,0xd055,1)!=3) fail("File 2 inherited File 1 Plasma");
    press_pause_key(128); press_pause_key(1);
    if(get(&port,0xd055,1)!=0) fail("File 2 Power selection failed");
    press_pause_key(64); press_pause_key(64); press_pause_key(1);
    if(get(&port,0xd055,1)!=3) fail("File 2 lost its legacy Spazer");
    puts("Suit screen, all five beam selections, firing, missile override and separate save inventories passed.");
}

/* Start at 483 energy on an older five-tank file. Leave one pickup
   available on the first boot, then exercise the fully collected legacy file. */
static void check_sixth_tank(void) {
    unsigned char battery[32768];
    const unsigned flags[] = {0x1027,0x1122,0x1137,0x1164,0x116a,0x1020};
    memset(battery,255,sizeof battery);
    memcpy(battery,ruins_save_header,sizeof ruins_save_header);
    for (unsigned i=0;i<5;i++) battery[flags[i]]=2;
    if (!port.core->loadSave(port.core,VFileMemChunk(battery,sizeof battery)))
        fail("Could not mount five-tank save");
    boot_to_game(&port,false);
    if (get(&port,0xd050,1)!=5) fail("Uncollected sixth tank was granted");
    /* Enter the normal item handler with the event posted by a tank actor. */
    port.core->busWrite8(port.core,port.base+0xd06c,12);
    hold_keys(0,20);
    if (get(&port,0xd050,1)!=6 || get(&port,0xd052,1)!=6 || get(&port,0xd051,1)!=0x99)
        fail("Sixth tank did not refill to 699 energy");

    battery[flags[5]]=2;
    if (!port.core->loadSave(port.core,VFileMemChunk(battery,sizeof battery)))
        fail("Could not mount legacy six-pickup save");
    port.core->reset(port.core);
    for (unsigned i=0;i<600;i++) {
        step(&port,0);
        if (get(&port,0xff9b,1)==1 && get(&port,0xff97,1)==166) break;
    }
    const unsigned sixth_obj=0x07000000+8*96;
    if (port.core->busRead16(port.core,sixth_obj)!=110 ||
        port.core->busRead16(port.core,sixth_obj+4)!=415)
        fail("File selection did not show the sixth empty tank");
    boot_to_game(&port,false);
    hold_keys(0,12);
    if (get(&port,0xd050,1)!=6 || get(&port,0xd052,1)!=4 || get(&port,0xd051,1)!=0x83 ||
        port.core->busRead16(port.core,sixth_obj)!=2 || port.core->busRead16(port.core,sixth_obj+4)!=415)
        fail("Legacy tank capacity, current energy or HUD was incorrect");
    port.core->busWrite8(port.core,port.base+0xff9b,9);
    hold_keys(0,8);
    if (port.core->busRead8(port.core,0x0e00001f)!=6)
        fail("Restored capacity was not saved");
    boot_to_game(&port,false);
    if (get(&port,0xd050,1)!=6) fail("Saved sixth tank did not survive reset");
    puts("Sixth pickup, legacy save recovery, both tank displays and cold reload passed.");
}
/* Load just above the shaft and enter the actual Queen fight by falling. */
static void check_queen_pause(void) {
    unsigned char battery[32768];
    const unsigned char header[] = {
        1,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,0xa7,1,0xe0,3,0xc0,1,0xb0,3,
        0xbc,0x59,8,0xbc,0x71,0x80,0x4c,0x80,0x40,14,0x75,0x75,0x75,0x6d,
        1,4,0x63,2,0x80,0,7,0,1,6,8,1,8,0x42,2,1
    };
    memset(battery,255,sizeof battery);
    memcpy(battery,header,sizeof header);
    if (!port.core->loadSave(port.core,VFileMemChunk(battery,sizeof battery)))
        fail("Could not mount Queen entrance fixture");
    boot_to_game(&port,false);
    hold_keys(0,320);
    if (get(&port,0xd08b,1)!=0x11 || get(&port,0xd00e,1))
        fail("Did not enter the Queen fight");

    /* Include health, attack state, head position, foot animation and Samus. */
    const unsigned fields[]={0xc3d3,0xc3c3,0xc3cf,0xc3a8,0xc3a9,0xc3c8,0xc3c9,
                             0xd020,0xd051,0xd052,0xffc2,0xffc3,0xffc0,0xffc1};
    unsigned char paused[sizeof fields/sizeof *fields];
    hold_keys(8,12);
    if (get(&port,0xff9b,1)!=8 || port.core->busRead16(port.core,0x04000000)!=0x0100)
        fail("Start did not open the map in the Queen fight");
    for (unsigned i=0;i<sizeof paused;i++) paused[i]=get(&port,fields[i],1);
    unsigned chrome=map_chrome_hash();
    unsigned music_timer=get(&port,0xcf3f,1), music_advanced=0;
    for (unsigned t=0;t<90;t++) {
        step(&port,t<15 ? 8 : t<40 ? 16 : 0);
        if (get(&port,0xff9b,1)!=8 || map_chrome_hash()!=chrome)
            fail("Queen pause map closed or flickered");
        music_advanced |= get(&port,0xcf3f,1)!=music_timer;
        for (unsigned i=0;i<sizeof paused;i++)
            if (get(&port,fields[i],1)!=paused[i]) fail("Fight advanced on the pause map");
    }
    if (!music_advanced) fail("Song sequencer stopped on the pause map");
    hold_keys(8,4);
    hold_keys(0,45);
    if (get(&port,0xff9b,1)!=4 || get(&port,0xd08b,1)!=0x11 ||
        port.core->busRead16(port.core,0x04000000)==0x0100 ||
        get(&port,0xc3a8,1)==paused[3] || get(&port,0xc3d3,1)!=paused[0])
        fail("Queen did not resume her attack after closing the map");
    /* Queen graphics extend 16 tiles beyond the usual enemy sheet. */
    const unsigned char queen_tail[]={5,5,3,3,3,3,3,3,3,3,4,4,3,3,3,2};
    unsigned seen=0;
    for (unsigned t=0;t<270;t++) {
        step(&port,0);
        for (unsigned j=0;j<40;j++) {
            unsigned addr=0x07000000+8*j;
            if (port.core->busRead16(port.core,addr)&512) continue;
            unsigned attr=port.core->busRead16(port.core,addr+4), tile=attr&1023;
            if (tile<0xf0 || tile>0xff) continue;
            if (((attr>>12)&7)!=queen_tail[tile-0xf0]) fail("Queen sprite used an item palette");
            seen|=1u<<(tile-0xf0);
        }
    }
    if ((seen&3)!=3) fail("Missing both halves of the Queen attack sprite");
    puts("Queen pause, attack animation and sprite palettes passed.");
}
static int pillar_front_visible(void) {
    /* First row of World's three-column front-facing Samus metasprite. */
    for (unsigned i=0;i<38;i++) {
        unsigned p=0xc002+4*i;
        if (get(&port,p,1)==0 && get(&port,p+4,1)==1 && get(&port,p+8,1)==2 &&
            get(&port,p+12,1)==0x10) return 1;
    }
    return 0;
}

static void check_save_border(void) {
    color_t rim=mColorFrom555(0x5be7);
    for (unsigned x=41;x<=198;x++)
        if ((port.pixels[256*141+x]&M_COLOR_WHITE)!=rim ||
            (port.pixels[256*154+x]&M_COLOR_WHITE)!=rim)
            fail("Missing horizontal save dialog outline");
    for (unsigned y=142;y<154;y++)
        if ((port.pixels[256*y+41]&M_COLOR_WHITE)!=rim ||
            (port.pixels[256*y+198]&M_COLOR_WHITE)!=rim)
            fail("Missing vertical save dialog outline");
}

/* The Tower pillar checkpoint, with six tanks, seven energy and no missiles. */
static void check_platform_recharge(const char *rom) {
    unsigned char battery[32768];
    const unsigned char header[] = {
        1,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,0x6c,10,0x8b,10,0x8d,10,0x7b,10,
        0x20,0x6d,7,0,0x48,0x80,0x4a,0x80,0x42,14,0x5e,0x54,0x5e,0x6d,4,6,
        7,0,0x50,1,0,0,0,2,8,0x16,3,0x19,2,8
    };
    memset(battery,255,sizeof battery);
    memcpy(battery,header,sizeof header);
    if (!port.core->loadSave(port.core,VFileMemChunk(battery,sizeof battery)))
        fail("Could not mount Tower pillar fixture");
    boot_to_game(&port,false);
    hold_keys(0,25);
    if (!get(&port,0xd07d,1) || get(&port,0xd051,2)!=7 || get(&port,0xd053,2)!=0)
        fail("Tower pillar did not wait for Start");
    check_save_border();

    if (get(&port,0xffc2,2)!=0xa80 || !pillar_front_visible())
        fail("Off-center legacy load did not settle on the pillar");
    for (unsigned side=0;side<2;side++) {
        hold_keys(side ? 16 : 32,4);
        int last=get(&port,0xffc2,2);
        if ((side ? last<=0xa80 : last>=0xa80) || pillar_front_visible())
            fail("Movement did not release pillar pose");
        for (unsigned i=0;i<24;i++) {
            step(&port,0);
            int x=get(&port,0xffc2,2);
            if (abs(x-last)>1 || abs(x-0xa80)>abs(last-0xa80))
                fail("Pillar centering jumped or moved away from center");
            last=x;
        }
        if (last!=0xa80 || !pillar_front_visible()) fail("Missing centered reload pose");
    }
    unsigned wall=displayed_hash(0,32,110,106);
    const unsigned ring=0x07000000+8*98;
    step(&port,8);
    unsigned phases=0, visible=0, first_y=0, last_y=0;
    for (unsigned i=0;i<50;i++) {
        step(&port,0);
        check_save_border();
        if (!pillar_front_visible()) fail("Pillar save lost front pose");
        if (displayed_hash(0,32,110,106)!=wall)
            fail("Stationary room scenery changed when saving");
        unsigned attr=port.core->busRead16(port.core,ring);
        if (attr&512) continue;
        unsigned y=attr&255, x=port.core->busRead16(port.core,ring+2)&511;
        unsigned tile=port.core->busRead16(port.core,ring+4)&1023;
        if (tile!=416 && tile!=420 && tile!=424) fail("Unexpected recharge artwork");
        if (!phases) first_y=y;
        phases|=1u<<((tile-416)/4);
        last_y=y;
        color_t mint=mColorFrom555(0x5be7);
        for (unsigned row=y;row<y+8 && row<160;row++)
            for (unsigned col=x;col<x+32 && col<240;col++)
                visible+=(port.pixels[256*row+col]&M_COLOR_WHITE)==mint;
    }
    if (phases!=7 || first_y<last_y+30 || !visible || !(port.core->busRead16(port.core,ring)&512))
        fail("Missing visible recharge sweep or animation end");
    if (get(&port,0xd051,2)!=0x699 || get(&port,0xd053,2)!=0x150 ||
        get(&port,0xd084,2)!=0x699 || get(&port,0xd086,2)!=0x150)
        fail("Tower save did not fill inventory and HUD to capacity");

    void *saved=NULL;
    size_t size=port.core->savedataClone(port.core,&saved);
    if (size!=sizeof battery || !saved) fail("Could not clone pillar save");
    stop(&port);
    start(&port,rom,1);
    if (!port.core->loadSave(port.core,VFileMemChunk(saved,size))) fail("Could not reopen pillar save");
    free(saved);
    boot_to_game(&port,false);
    if (get(&port,0xffc2,2)!=0xa80 || get(&port,0xffc0,2)!=0xa6c ||
        get(&port,0xd051,2)!=0x699 || get(&port,0xd053,2)!=0x150)
        fail("Pillar location or refilled inventory lost on cold boot");
    /* The Tower pillar cap is at metatile (8,8) in World E:AA.
       Move off it so Start opens the map through the normal controls. */
    hold_keys(16,60); hold_keys(0,5);
    if (get(&port,0xff4a,1)!=136 || !(port.core->busRead16(port.core,0x07000000+8*106)&512))
        fail("Save dialog outline stayed visible off the pillar");
    hold_keys(8,3); hold_keys(0,7);
    /* The helmet overlaps the right side of the S. Sample its exposed strokes. */
    if (get(&port,0xff9b,1)!=8 || map_ink(65,79)!=6 || map_ink(64,83)!=6)
        fail("Missing Tower save platform at its local map position");
    hold_keys(4,3); hold_keys(0,6);
    if (map_ink(69,81)!=6 || map_ink(72,84)!=6)
        fail("Missing Tower save platform on the sector overview");
    hold_keys(8,3); hold_keys(0,5);
    puts("Pillar Start, recharge animation, full HUD and SRAM cold boot passed.");
}

static void check_death_view(void) {
    /* Let World handle the death animation from its first tick in the Tower. */
    hold_keys(0,20);
    unsigned wall=displayed_hash(0,32,32,100);
    port.core->busWrite8(port.core,port.base+0xd059,32);
    port.core->busWrite8(port.core,port.base+0xd063,1);
    port.core->busWrite8(port.core,port.base+0xff9b,6);
    for (unsigned i=0;i<240;i++) {
        step(&port,0);
        if (!(get(&port,0xff40,1)&128)) {
            if (i<120) fail("Game Over loaded before the suit dissolve finished");
            return;
        }
        if (displayed_hash(0,32,32,100)!=wall) fail("Room margin changed during death");
    }
    fail("Death animation did not reach the Game Over transfer");
}

static void check_ending(void) {
    /* Enter the real credits loader with a two-hour completion time. */
    boot_to_game(&port,false);
    port.core->busWrite8(port.core,port.base+0xd099,2);
    port.core->busWrite8(port.core,port.base+0xd066,0);
    port.core->busWrite8(port.core,port.base+0xff9b,0x12);
    hold_keys(0,8100);
    if (get(&port,0xff9b,1)!=0x13 || get(&port,0xd097,1)!=0x15)
        fail("Credits failed to reach the final suitless pose");
    /* Screen pixels sampled from the same pose on the Redux GBC core,
       translated by the 40,8 display offset. */
    const unsigned sample[][3]={
        {167,57,0x119c}, {167,60,0x2dd9}, {167,61,0x4eff},
        {157,90,0x0405}, {158,90,0x4eff}, {159,90,0x2dd9}
    };
    for (unsigned i=0;i<sizeof sample/sizeof *sample;i++)
        if ((port.pixels[256*sample[i][1]+sample[i][0]]&M_COLOR_WHITE)!=mColorFrom555(sample[i][2]))
            fail("Ending Samus colors differ from the Redux pose");
    unsigned green=0;
    for (unsigned y=128;y<136;y++)
        for (unsigned x=97;x<134;x++)
            green+=(port.pixels[256*y+x]&M_COLOR_WHITE)==mColorFrom555(0x5731);
    if (!green) fail("Ending timer lost its green digits");
    puts("Death viewport, final Samus colors and ending timer passed.");
}

void finish_wide_check(const char *rom) {
    if (!hurt_visible || !hurt_blink) fail("Missing colored damage blink during cave combat");
    if (icon_frames != 3) fail("Missing original HUD Metroid animation frame");
    if (!spawn_left || !spawn_right || !drawn_left || !drawn_right)
        fail("Missing enemy activation or sprite at a horizontal edge");
    if (farthest_shot < 234) fail("Passage beam failed to cross the right margin");
    printf("Enemy entries at both edges, passage beam at x=%u.\n", farthest_shot);
    void *battery=NULL;
    size_t size=port.core->savedataClone(port.core,&battery);
    /* The overview must keep the Room Map's F:77 -> A:44 doorway
       immediately east of the surface, despite the different native coordinates. */
    hold_keys(8,3); hold_keys(0,6);
    hold_keys(4,3); hold_keys(0,12);
    if (map_ink(82,84)!=6 || map_ink(83,84)!=6)
        fail("Sector Map separated the connected surface and cave rooms");
    hold_keys(4,3); hold_keys(0,12);
    /* Pan the local view, then browse from bank F through 9 to A. */
    hold_keys(16,6); hold_keys(0,6);
    hold_keys(32,6); hold_keys(0,6);
    hold_keys(256,3); hold_keys(0,6);
    hold_keys(256,3); hold_keys(0,6);
    /* Both faces of A:45/46 are open in World tile rows 18..29.
       On the eight-pixel overview the opening is below the centerline. */
    for (unsigned y=1;y<=6;y++) {
        unsigned ink=y>=4 ? 4 : 3;
        if (map_ink(82,80+y)!=ink || map_ink(83,80+y)!=ink)
            fail("Incorrect height of the surveyed cave corridor on the sector map");
    }
    hold_keys(4,3); hold_keys(0,6);
    hold_keys(8,3); hold_keys(0,6);
    expect_minimap((1<<5)|(1<<6)|(1<<7));
    /* The passage crosses from F:77 east into A:44 and returns west. */
    port.core->busWrite8(port.core,port.base+0xff9b,9);
    hold_keys(0,8);
    const unsigned links=0x0e005400;
    const unsigned char expected[]={2,0,0x77,6,0x44,1,0x44,9,0x77,6};
    for (unsigned i=0;i<sizeof expected;i++)
        if (port.core->busRead8(port.core,links+i)!=expected[i])
            fail("Survey did not record the World door in both directions");
    if (!port.core->savedataRestore(port.core,battery,size,true)) fail("Could not restore pre-save fixture");
    free(battery);
    boot_to_ship(&port);
    step(&port, 64);
    for (unsigned i = 0; i < 16; ++i) step(&port, 0);
    port.core->busWrite8(port.core, port.base+0xd08a, 0);
    for (unsigned dir = 1; dir <= 8; dir *= 2) {
        check_clear_shot(0, dir);
        check_clear_shot(8, dir);
    }
    puts("Beam and missile reached and expired at all four edges.");
    for (unsigned left = 0; left < 2; ++left)
        for (unsigned down = 0; down < 2; ++down)
            for (unsigned missile = 0; missile < 2; ++missile)
                check_trigger(left, down, missile);
    check_ship_firing();
    check_aim_beams();
    check_landing_parallax();
    check_map_controls();
    check_shaft_camera(0);
    check_shaft_camera(1);
    check_scrolling_door(0);
    check_scrolling_door(1);
    check_sixth_tank();
    check_suit_screen();
    check_queen_pause();
    check_platform_recharge(rom);
    check_death_view();
    check_ending();
    puts("L aim, four shot directions, missiles and all four beam upgrades passed.");
    if (checked < 630000) fail("Insufficient terrain coverage");
    printf("Matched %u terrain samples along the sides, top and bottom.\n", checked);
}
