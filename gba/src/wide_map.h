#ifndef M2_WIDE_MAP_H
#define M2_WIDE_MAP_H
unsigned wide_saved_tanks(unsigned slot);
void map_load(unsigned existing);
void wide_save_platform(void);
void wide_settle_on_pillar(void);
unsigned wide_pillar_front(void);
void wide_save_pillar_position(unsigned address);
void map_pickup(unsigned item);
void map_queen(void);
void map_visit(void);
unsigned wide_minimap_mask(void);
int map_display(unsigned keys, const uint16_t *surface, const uint16_t *cave,
                const uint32_t *pose, const uint8_t *banks);
void wide_missile_key(unsigned keys);
#endif
