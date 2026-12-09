.syntax unified
.arm
.section .start, "ax"
.global _start
_start:
    b boot
    .space 156
    .ascii "METROID II  "
    .ascii "M2GE00"
    .byte 0x96
    .space 13
boot:
    mov r0, #0x04000000
    mov r1, #0
    strh r1, [r0, #0x0]  @ display off while setting up
    ldr sp, =0x03007e00
    ldr r0, =__fast_image
    ldr r1, =__fast_start
    ldr r3, =__fast_end
3:  cmp r1, r3
    ldrlo r2, [r0], #4
    strlo r2, [r1], #4
    blo 3b
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
1:  cmp r0, r1
    strlo r2, [r0], #4
    blo 1b
    ldr r0, =__ewram_start
    ldr r1, =__ewram_end
2:  cmp r0, r1
    strlo r2, [r0], #4
    blo 2b
    ldr r0, =game_main
    bx r0
