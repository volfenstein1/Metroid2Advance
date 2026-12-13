#include "../replay.h"

static unsigned reg16(unsigned offset) {
    return port.core->busRead16(port.core, 0x04000000 + offset);
}

/* The visor rim is seven pixels wide and the hatch rail is sixteen.
   Compare their visible midpoints to within half a pixel. */
static int span_center(unsigned row, color_t color, unsigned width) {
    int first=-1, last=-1;
    for (int x=104; x<148; ++x) {
        if ((port.pixels[256*row+x] & M_COLOR_WHITE) != color) continue;
        if (first < 0) first=x;
        last=x;
    }
    if (first < 0 || last-first+1 != (int)width) fail("Missing visor or hatch rail");
    return first+last;
}

/* Mount the cartridge's real initial file data as an occupied slot.
   The saved floor position distinguishes Continue from a fresh arrival. */
static void check_continue(const char *world_path, const char *port_path) {
    start(&world, world_path, 0);
    boot_to_ship(&world);
    uint8_t battery[32768];
    memset(battery, 255, sizeof battery);
    for (unsigned i=0; i<8; i++) battery[i]=0x01+0x22*i;
    for (unsigned i=0; i<0x26; i++) battery[8+i]=get(&world,0xd800+i,1);
    stop(&world);
    start(&port, port_path, 1);
    struct VFile *file=VFileMemChunk(battery,sizeof battery);
    if (!file || !port.core->loadSave(port.core,file)) fail("Could not mount Continue fixture");
    boot_to_game(&port,true);
    if (!get(&port,0xd079,1) || get(&port,0xffc2,2)!=1608 ||
        get(&port,0xffc0,2)!=2004 || reg16(0x0a)==(26<<8))
        fail("Continue did not restore the saved floor position");
    stop(&port);
}

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&port, argv[2], 1);
    port.core->reset(port.core);
    for (frame=0; frame<600; frame++) {
        step(&port, 0);
        if (get(&port, 0xff9b, 1)==1 && get(&port, 0xff97, 1)==166) break;
    }
    step(&port, 8);
    for (frame=0; frame<600; frame++) {
        step(&port, 0);
        if (get(&port, 0xff9b, 1)==4) break;
    }
    int last_row = -1;
    unsigned descent = 0, lift = 0, previous_y = 1956;
    uint8_t settled_hull[240*160];
    for (frame = 1; frame <= 180; ++frame) {
        step(&port, frame < 155 ? 1|8|16 : 0);
        /* Inspect every displayed frame, including the first reveal and
           the arrival-to-gameplay handoff. Tracking just the lowest hull
           pixel misses a flash elsewhere on screen. Gold is hull-only. */
        unsigned gold=0;
        for (unsigned row=0; row<160; row++) {
            for (unsigned col=0; col<240; col++) {
                unsigned i=row*240+col;
                unsigned hull=(port.pixels[256*row+col] & M_COLOR_WHITE)==M_RGB8_TO_NATIVE(0xe7ad63);
                gold+=hull;
                if (frame==162) settled_hull[i]=hull;
                if (frame>162 && settled_hull[i]!=hull)
                    fail("Settled hull flickered across arrival handoff");
            }
        }
        /* Only the narrow engine pods enter before update 15. A stale
           scroll on the first reveal used to flash 1,957 hull pixels. */
        if (frame<15 && gold>64) fail("Hull flashed before descending into view");
        unsigned y = get(&port, 0xffc0, 2);
        unsigned x = get(&port, 0xffc2, 2);
        if (x != 1536 || get(&port, 0xff9b, 1) != 4) {
            fprintf(stderr, "Arrival location (%u,%u) mode %u\n", x, y, get(&port, 0xff9b, 1));
            fail("Fresh file did not stay at the hatch during arrival");
        }
        /* Follow the lowest gold hull pixel at a fixed screen column.
           The camera stays still until the lift starts tracking Samus. */
        if (frame >= 6 && frame <= 110) {
            int row = -1;
            for (int i=0; i<160; ++i)
                if ((port.pixels[256*i+78] & (M_COLOR_RED|M_COLOR_GREEN|M_COLOR_BLUE)) == M_RGB8_TO_NATIVE(0xe7ad63)) row=i;
            if (row < last_row) fail("Ship reversed direction");
            if (row > last_row) descent++;
            last_row = row;
        }
        /* Once the full width enters the picture, the gold hull edges
           must stay equidistant from the screen edges through touchdown. */
        if (frame >= 40 && frame <= 112) {
            unsigned left=240, right=0;
            for (unsigned row=0; row<160; row++) {
                for (unsigned col=0; col<240; col++) {
                    if ((port.pixels[256*row+col] & M_COLOR_WHITE) != M_RGB8_TO_NATIVE(0xe7ad63)) continue;
                    if (col<left) left=col;
                    if (col>right) right=col;
                }
            }
            if (left!=18 || right!=221) fail("Landing ship drifted off screen center");
        }
        if (frame == 145) {
            int helmet=span_center(56,M_RGB8_TO_NATIVE(0xd64a4a),7);
            int hatch=span_center(84,M_RGB8_TO_NATIVE(0x182939),16);
            if (abs(helmet-hatch)>1) fail("Samus rose off-center through the hatch");
        }
        /* Check contact on both the arrival layer and normal gameplay layer. */
        if (frame == 166 || frame == 178) {
            unsigned mask=M_COLOR_WHITE;
            for (unsigned x=115; x<=125; x+=10) {
                if ((port.pixels[256*91+x] & mask)!=M_RGB8_TO_NATIVE(0x6b2131) ||
                    (port.pixels[256*92+x] & mask)!=M_RGB8_TO_NATIVE(0xa5d6de))
                    fail("Boot sole did not meet the raised deck");
            }
        }
        if (y != previous_y) {
            if (last_row < 90 || frame < 110 || y+1 != previous_y) fail("Lift moved before touchdown or skipped a step");
            lift++;
        }
        previous_y = y;
    }
    if (descent < 40 || lift != 48 || previous_y != 1908)
        fail("Missing descent or hatch lift");
    step(&port,64);
    for (unsigned i=0; i<10; i++) step(&port,0);
    if (get(&port,0xffc0,2)!=1908 || get(&port,0xd020,1)!=0)
        fail("Lift did not support Samus at the center after handoff");
    step(&port,8);
    for (unsigned i=0; i<20; i++) step(&port,0);
    if (get(&port,0xff9b,1)!=8) fail("Could not pause on the raised lift");
    step(&port,8);
    for (unsigned i=0; i<20; i++) step(&port,0);
    if (get(&port,0xff9b,1)!=4 || get(&port,0xffc0,2)!=1908)
        fail("Lost lift support when resuming from the map");
    void *state=malloc(port.core->stateSize(port.core));
    if (!state || !port.core->saveState(port.core,state)) fail("Could not save roof state");
    for (unsigned direction=16; direction<=32; direction*=2) {
        if (!port.core->loadState(port.core,state)) fail("Could not restore roof state");
        for (unsigned i=0; i<120; i++) step(&port,direction);
        unsigned x=get(&port,0xffc2,2);
        if ((direction==16 ? x<=1648 : x>=1424) || get(&port,0xffc0,2)!=2004)
            fail("Walking off the roof did not reach the exterior floor");
    }
    if (!port.core->loadState(port.core,state)) fail("Could not restore hatch state");
    unsigned peak=1908;
    for (unsigned i=0; i<135; i++) {
        step(&port,i<31 ? 1 : 0);
        unsigned y=get(&port,0xffc0,2);
        if (y<peak) peak=y;
    }
    if (peak>=1908 || get(&port,0xffc2,2)!=1536 || get(&port,0xffc0,2)!=1964 ||
        get(&port,0xd020,1)!=0)
        fail("Jumping from the lift did not reopen the hatch into the ship");
    free(state);
    if (reg16(0x0a) == (26 << 8)) fail("Arrival layer remained active on the roof");
    stop(&port);
    check_continue(argv[1],argv[2]);
    mStandardLoggerDeinit(&logger);
    puts("Fresh-file touchdown, hatch lift and playable roof passed.");
}
