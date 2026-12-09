.section .rodata
.balign 4
.global cartridge
cartridge:
.incbin "build/generated/data.bin"

.balign 4
.asciz "SRAM_V113"
