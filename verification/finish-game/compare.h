#ifndef M2_FINISH_GAME_COMPARE_H
#define M2_FINISH_GAME_COMPARE_H
void verify_phase_five(const char *approach, const char *crossing, const char *route);
void verify_ending_supplies(const char *route, const char *world_rom, const char *port_rom);
void verify_to_alpha_refill(const char *route);
void verify_sixth_quake(const char *route);
void verify_finish_segment(const char *route, unsigned last_frame, unsigned remaining);
void verify_queen_to_credits(const char *const routes[6]);
void verify_finish_game(const char *directory, const char *world_rom, const char *port_rom);
#endif
