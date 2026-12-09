#include "../finish-game/compare.h"
#include "../replay.h"
#include "../first-ruins/compare.h"
#include "../second-alpha/compare.h"
#include "../second-quake/compare.h"
#include "../second-ruins/compare.h"
#include "../varia-suit/compare.h"
#include "../first-gamma/compare.h"
#include "../second-gamma/compare.h"
#include "../third-quake/compare.h"
#include "../space-jump/compare.h"
#include "../lower-ruins-gamma/compare.h"
#include "../plasma-beam/compare.h"
#include "../spike-shaft-alpha/compare.h"
#include "../western-gamma/compare.h"
#include "../eastern-gamma/compare.h"
#include "../webbed-alpha/compare.h"
#include "../webbed-gamma/compare.h"
#include "../refill-gamma/compare.h"
#include "../husk-gamma/compare.h"
#include "../fourth-quake/compare.h"
#include <stdlib.h>
#include <string.h>

/* Each file records only hardware button input. Counterfactual branches
   and the cold boot are driven by the host, never by writes into game RAM. */
static const char *before_path;
struct audio_probe {
    struct mAVStream stream;
    unsigned samples, changes, sampled_frame;
    int16_t last_left, last_right;
};
static struct audio_probe audio[2];

static void sample(struct mAVStream *stream, int16_t left, int16_t right) {
    struct audio_probe *a = (struct audio_probe *)stream;
    if (a->sampled_frame != frame) {
        a->sampled_frame = frame;
        a->samples = a->changes = 0;
    }
    a->samples++;
    if (left != a->last_left || right != a->last_right) a->changes++;
    a->last_left = left;
    a->last_right = right;
}

static unsigned wet_frames;
static void check_wet(void) {
    equal_field(0xd062, 1);
    expect_field(0xd089, 1, 0x47);
    if (get(&world, 0xd062, 1)) {
        wet_frames++;
        expect_field(0xd058, 1, 11);
        expect_field(0xd80d, 2, 0x5480);
    }
}

static void check_before_quake(void) {
    struct game *games[] = {&world, &port};
    void *states[2];
    for (unsigned i = 0; i < 2; i++) {
        struct mCore *c = games[i]->core;
        states[i] = malloc(c->stateSize(c));
        if (!states[i] || !c->saveState(c, states[i])) fail("Could not snapshot the fork at the cavern");
    }
    unsigned at = frame;
    play_recording(before_path, check_wet);
    if (frame != 4642 || !wet_frames) fail("Pre-quake route did not contact acid");
    for (unsigned i = 0; i < 2; i++) {
        if (!games[i]->core->loadState(games[i]->core, states[i])) fail("Could not restore the hunt");
        free(states[i]);
    }
    frame = at;
}

static void audible(void) {
    for (unsigned i = 0; i < 2; i++) {
        if (!audio[i].samples || !audio[i].changes)
            fail(i ? "GBA audio samples stayed constant" : "World audio samples stayed constant");
    }
    if (!(port.core->busRead8(port.core, 0x04000084) & 0x0f)) fail("No active GBA PSG channel");
}

static void checkpoint_sound(unsigned addr, unsigned id) {
    expect_field(addr, 1, id);
    audible();
}

static bool saw_missile;
static void check_hunt(void) {
    /* Observe these throughout the route, including every update of the quake,
       hatching, death, doors, music sequence and the visible Metroid count. */
    equal_field(0xd051,2); equal_field(0xd053,2);
    equal_field(0xd084,2); equal_field(0xd086,2);
    static const unsigned bytes[] = {0xd089,0xd09a,0xd083,0xc465,0xcedd,0xd04d,0xcec1,0xcec8,0xced6,0xcfe6};
    for (unsigned i = 0; i < sizeof(bytes)/sizeof(*bytes); i++) equal_field(bytes[i], 1);
    equal_field(0xd80d, 2);
    if (frame >= 7321 && frame < 7526) {
        for (unsigned slot = 0xdd00; slot < 0xdd30; slot += 0x10) {
            if (get(&world, slot, 1) == 8) { expect_field(slot, 1, 8); saw_missile = true; }
        }
        equal_field(0xc60c, 1);
    }
    switch (frame) {
    case 3334:
        expect_position(883, 36);
        check_before_quake();
        break;
    case 4951: expect_position(378,1681); expect_field(0xd051,2,0x94); break;
    case 7055:
        expect_position(215,383); expect_field(0xc603,1,0xa0); expect_field(0xc60c,1,5);
        checkpoint_sound(0xcedd,0x0c);
        break;
    case 7321:
        expect_field(0xd04d,1,8); expect_field(0xd053,2,0x29); checkpoint_sound(0xcec1,8);
        break;
    case 7358: expect_field(0xc60c,1,4); checkpoint_sound(0xcec1,0x1b); break;
    case 7380: expect_field(0xc60c,1,3); break;
    case 7410: expect_field(0xc60c,1,2); break;
    case 7442: expect_field(0xc60c,1,1); break;
    case 7526:
        if (!saw_missile) fail("No live missile during fight");
        expect_position(173,421); expect_field(0xc60c,1,0); expect_field(0xc465,1,2);
        expect_field(0xd089,1,0x46); expect_field(0xd09a,1,0x38); expect_field(0xd053,2,0x21);
        checkpoint_sound(0xced6,0x0d);
        break;
    case 8214: expect_field(0xd083,1,0xfe); break;
    case 8215: expect_field(0xcedd,1,0x0e); break;  /* silent first update of the quake track */
    case 8216: checkpoint_sound(0xcedd,0x0e); break;
    case 8724: expect_field(0xd083,1,0); break;
    case 9535: expect_field(0xd051,2,0x29); break;
    case 9618: expect_field(0xd051,2,0x34); expect_field(0xd084,2,0x29); checkpoint_sound(0xcec1,0x0e); break;
    case 9623: expect_position(1079,408); expect_field(0xd051,2,0x34); expect_field(0xd084,2,0x34); break;
    case 9914: expect_field(0xd053,2,0x26); break;
    case 13192: expect_field(0xd058,1,11); expect_field(0xd80d,2,0x5594); break;
    case 13339:
        expect_field(0xd058,1,11); expect_field(0xd062,1,0);
        if (get(&world,0xffc0,2) < 210 || get(&port,0xffc0,2) < 210) fail("Did not descend through drained passage");
        break;
    case 14108: expect_position(1142,172); expect_field(0xd07d,1,255); expect_field(0xff9b,1,9); break;
    case 14109: checkpoint_sound(0xcec1,0x1c); break;
    }
}

static void saved_player(void) {
    expect_position(1142,172);
    expect_field(0xd058,1,15); expect_field(0xd0a3,1,0);
    expect_field(0xd045,1,0); expect_field(0xd055,1,0);  /* equipment and beam */
    expect_field(0xd050,1,0); expect_field(0xd051,2,3);
    expect_field(0xd081,2,0x30); expect_field(0xd053,2,0x26);
    expect_field(0xd089,1,0x46); expect_field(0xd09a,1,0x38);
    expect_field(0xd80d,2,0x5080);
}

static void check_resumed(void) {
    equal_field(0xd089,1); equal_field(0xd051,2); equal_field(0xd053,2);
    equal_field(0xd80d,2); equal_field(0xd00e,1);
}

int main(int argc, char **argv) {
    const bool check_timing = argc == 37 || argc == 39 || argc == 41 || argc == 43 || argc == 45 || argc == 47 || argc == 50 || argc == 51;
    if (!check_timing && argc != 19 && argc != 21 && argc != 24 && argc != 26 && argc != 28 && argc != 30 && argc != 32 && argc != 34 &&
        (argc < 6 || argc > 16 || argc % 2))
        fail("Expected both cartridges and checkpoint recordings in progression order");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    struct game *games[] = {&world, &port};
    for (unsigned i = 0; i < 2; i++) {
        start(games[i], argv[1+i], i);
        audio[i].stream.postAudioFrame = sample;
        games[i]->core->setAVStream(games[i]->core, &audio[i].stream);
        boot_to_ship(games[i]);
    }
    before_path = argv[4];
    frame = 509;
    compare_playfield_and_state();
    play_recording(argv[3], check_hunt);
    if (frame != 14156) fail("Incomplete hunt");
    saved_player();
    cold_boot_saved_pair(argv[1], argv[2]);
    saved_player();
    frame = 0;
    compare_playfield_and_state();
    play_recording(argv[5],check_resumed);
    if (frame != 710) fail("Incomplete cold-boot route");
    expect_position(3475,211);
    expect_field(0xd058,1,11); expect_field(0xd80d,2,0x5594); expect_field(0xd062,1,0); expect_field(0xd051,2,3);
    puts("First hunt: all 13648 states and playfields match. Alpha, pickups, quake and PSG audio checks passed.");
    puts("Pre-quake acid: all 1308 frames match. All 8192 save bytes match.");
    puts("Cold boot: fresh cores restored file 1. All 710 inputs through the drained passage match.");
    if (argc >= 8) verify_first_ruins(argv[6], argv[7], argv[1], argv[2]);
    if (argc >= 10) verify_second_alpha(argv[8], argv[9], argv[1], argv[2]);
    if (argc >= 12) verify_second_quake(argv[10], argv[11], argv[1], argv[2]);
    if (argc >= 14) verify_second_ruins(argv[12], argv[13], argv[1], argv[2]);
    if (argc >= 16) verify_varia_suit(argv[14], argv[15], argv[1], argv[2]);
    if (argc >= 19) verify_first_gamma(argv[16], argv[17], argv[18], argv[1], argv[2]);
    if (argc >= 21) verify_second_gamma(argv[16], argv[19], argv[20], argv[1], argv[2]);
    if (argc >= 24) verify_third_quake(argv[16], argv[21], argv[22], argv[23], argv[1], argv[2]);
    if (argc >= 26) verify_space_jump(argv[21], argv[23], argv[24], argv[25], argv[1], argv[2]);
    if (argc >= 28) verify_lower_ruins_gamma(argv[26], argv[27], argv[1], argv[2],
                                           check_timing ? argv[34] : NULL);
    if (argc >= 30) verify_plasma_beam(argv[28], argv[29], argv[1], argv[2]);
    if (argc >= 32) verify_spike_shaft_alpha(argv[30], argv[31], argv[1], argv[2],
                                            check_timing ? argv[35] : NULL,
                                            check_timing ? argv[36] : NULL);
    if (argc >= 34) verify_western_gamma(argv[32], argv[33], argv[1], argv[2]);
    if (argc >= 39) verify_eastern_gamma(argv[37], argv[38], argv[1], argv[2]);
    if (argc >= 41) verify_webbed_alpha(argv[39], argv[40], argv[1], argv[2]);
    if (argc >= 43) verify_webbed_gamma(argv[41], argv[42], argv[1], argv[2]);
    if (argc >= 45) verify_refill_gamma(argv[43], argv[44], argv[1], argv[2]);
    if (argc >= 47) verify_husk_gamma(argv[45], argv[46], argv[1], argv[2]);
    if (argc >= 50) verify_fourth_quake(argv[47], argv[48], argv[49], argv[1], argv[2]);
    if (argc == 51) verify_finish_game(argv[50], argv[1], argv[2]);
    for (unsigned i=0; i<2; i++) stop(games[i]);
    mLogSetDefaultLogger(NULL);
    mStandardLoggerDeinit(&logger);
    return 0;
}
