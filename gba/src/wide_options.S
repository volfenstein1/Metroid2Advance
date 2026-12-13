.section .rodata.wide_options, "a"
.global wide_ledge_enabled, wide_slow_beep_enabled, wide_heavy_physics_enabled
.global wide_projectile_fx_enabled

/* Leave space between settings and after the last byte so an IPS record can
   include padding without resetting an option that was already applied. */
.balign 4
wide_ledge_enabled:        .byte LEDGE
.balign 4
wide_slow_beep_enabled:    .byte SLOW_BEEP
.balign 4
wide_heavy_physics_enabled: .byte HEAVY_PHYSICS
.balign 4
wide_projectile_fx_enabled: .byte PROJECTILE_FX
.balign 4
.global wide_arrival_enabled
wide_arrival_enabled: .byte ARRIVAL
.balign 4
