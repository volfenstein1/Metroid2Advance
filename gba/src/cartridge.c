#include "logic.h"

#define IO8 ((volatile uint8_t *)0x04000000)
unsigned save_enabled;

void cartridge_init(void) {
    const volatile uint8_t *sram = (const volatile uint8_t *)0x0e000000;
    for (unsigned i = 0; i < 0x2000; i++) ram[0x2000+i] = sram[i];
    IO8[0x84] = 0x80;
    IO8[0x82] = 2;  /* Use the four PSG channels at full volume. */
}

/* Preserve the music engine's individual writes, including repeated trigger
   and envelope writes. GBA adds gaps between the original PSG registers. */
void write_sound(unsigned addr, uint8_t value) {
    static const uint8_t registers[] = {
        0x60, 0x62, 0x63, 0x64, 0x65, 0,    0x68, 0x69,
        0x6c, 0x6d, 0x70, 0x72, 0x73, 0x74, 0x75, 0,
        0x78, 0x79, 0x7c, 0x7d, 0x80, 0x81, 0x84
    };
    if (addr >= 0xff30) {
        IO8[0x90 + addr-0xff30] = value;
    } else if (addr <= 0xff26) {
        unsigned offset = registers[addr-0xff10];
        /* While disabled, expose bank 0 to the CPU. Enable playback from
           that same bank after the DMG sequencer has loaded the waveform. */
        if (addr == 0xff1a) value = value & 0x80 ? 0x80 : 0x40;
        if (offset) IO8[offset] = value;
    }
}

/* Bounded LCD-off credits transfer; preserve the SRAM mirror and cartridge. */
unsigned copy_credits_bytes(unsigned address, const uint8_t *src, unsigned count) {
    volatile uint8_t *save = (volatile uint8_t *)0x0e000000 + address-0xa000;
    uint8_t *mirror = ram + address-0x8000;
    for (unsigned i = 0; i < count; i++) {
        uint8_t value = src[i];
        save[i] = mirror[i] = value;
        if (value == 0xf0) return i+1;
    }
    return count;
}
