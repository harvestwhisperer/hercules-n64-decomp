# Boot stub at 0x80000400 (IPL3 jumps here): set $sp, clear main .bss, call the game's boot
# function. SN toolchain boilerplate, not game code: only the stack, .bss bounds and boot
# function are the game's own.

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

nonmatching entrypoint, 0x3C

glabel entrypoint
    lui        $sp, %hi(D_800F3ED0)
    addiu      $sp, $sp, %lo(D_800F3ED0)
    lui        $t0, %hi(main_BSS_START)
    addiu      $t0, $t0, %lo(main_BSS_START)
    lui        $t1, %hi(main_BSS_END)
    addiu      $t1, $t1, %lo(main_BSS_END)
    beq        $t0, $t1, .L80000430
    nop
  .L80000420:
    addiu      $t0, $t0, 0x4
    sltu       $at, $t0, $t1
    bnez       $at, .L80000420
    sw        $zero, -0x4($t0)
  .L80000430:
    jal        func_80018850
    nop
    break      1, 2
endlabel entrypoint
    nop
