ENTRY(_start)
MEMORY {
    ROM (rx) : ORIGIN = 0x08000000, LENGTH = 32M
    IWRAM (rw) : ORIGIN = 0x03000000, LENGTH = 30K
    EWRAM (rw) : ORIGIN = 0x02000000, LENGTH = 256K
}
SECTIONS {
    .start : { KEEP(*(.start)) } > ROM
    /* Put the dispatcher and frequently visited sprite, collision and map
       routines on the ARM7's fast internal bus. */
    .fast : {
        __fast_start = .;
        *(.text.run .text.run_loading .text.run_queen .text.update_sprites .text.copy_enemy_bytes .text.wait_hblank)
        /* Queen masks and STAT work have scanline deadlines. Keep page_00_22
           in ROM to fit these measured hotspots within the 30K fast region. */
        *(.text.update_raster_line .text.update_queen_masks)
        *(.text.queen_lcd_handler .text.copy_queen_oam)
        *(.text.draw_enemy_entries)
        *(.text.skip_enemy_draw_slots .text.skip_inactive_slots)
        *(.text.copy_song_state)
        *(.text.write_map_tile .text.refresh_tile_overlap .text.background_mask .text.transfer_sprites)
        *(.text.sync_block_display .text.capture_dma_line .text.page_01_57)
        *(.text.page_01_4b .text.page_00_31 .text.page_00_33 .text.page_00_34)
        *(.text.page_00_08)
        . = ALIGN(4);
        __fast_end = .;
    } > IWRAM AT>ROM
    __fast_image = LOADADDR(.fast);
    .text : { *(.text*) *(.rodata*) } > ROM
    .ledge_art : { *(.ledge_art) } > ROM
    .bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > IWRAM
    .ewram (NOLOAD) : { __ewram_start = .; *(.ewram.ram) *(.ewram) . = ALIGN(4); __ewram_end = .; } > EWRAM
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment) }
}

ASSERT(ram == ORIGIN(EWRAM), "Comparison harness expects game memory at EWRAM base")
