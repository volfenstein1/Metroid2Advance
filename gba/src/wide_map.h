#ifndef M2_WIDE_MAP_H
#define M2_WIDE_MAP_H
unsigned wide_saved_tanks(unsigned slot);
unsigned wide_tick_play_clock(void);
void map_load(unsigned existing);
void wide_save_platform(void);
void wide_settle_on_pillar(void);
unsigned wide_pillar_front(void);
void wide_save_pillar_position(unsigned address);
void map_pickup(unsigned item);
void map_queen(void);
void map_visit(void);
/* Shared RGB555 colors for the pause maps and HUD minimap. */
enum { survey_black=0, survey_blue=21<<10, survey_light_blue=(31<<10)|(10<<5)|10,
       survey_green=(10<<10)|(31<<5)|10, survey_white=0x7fff };
enum { mini_visited=256, mini_east=1, mini_west=2, mini_north=4, mini_south=8 };
enum { mini_columns=4, mini_rows=3, mini_count=mini_columns*mini_rows,
       mini_player_col=(mini_columns-1)/2, mini_player_row=mini_rows/2 };
enum mini_update { mini_hidden, mini_cached, mini_changed };
enum mini_update wide_minimap_cells(uint16_t cells[mini_count]);
int map_display(unsigned keys, const uint16_t *surface,
                const uint32_t *pose, const uint8_t *banks);
void wide_missile_key(unsigned keys);
#endif
