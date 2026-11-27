.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osInvalDCache, 0xB0

glabel osInvalDCache
    blez       $a1, .L80096D34
    nop
    addiu      $t3, $zero, 0x2000
    sltu       $at, $a1, $t3
    beqz       $at, .L80096D3C
    nop
    addu       $t0, $a0, $zero
    addu       $t1, $a0, $a1
    sltu       $at, $t0, $t1
    beqz       $at, .L80096D34
    nop
    addiu      $t1, $t1, -0x10
    andi       $t2, $t0, 0xF
    beqz       $t2, .L80096D04
    nop
    subu       $t0, $t0, $t2
    cache      0x15, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    beqz       $at, .L80096D34
    nop
    addiu      $t0, $t0, 0x10
  .L80096D04:
    andi       $t2, $t1, 0xF
    beqz       $t2, .L80096D24
    nop
    subu       $t1, $t1, $t2
    cache      0x15, 0x10($t1) /* handwritten instruction */
    sltu       $at, $t1, $t0
    bnez       $at, .L80096D34
    nop
  .L80096D24:
    cache      0x11, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L80096D24
    addiu     $t0, $t0, 0x10
  .L80096D34:
    jr         $ra
    nop
  .L80096D3C:
    lui        $t0, 0x8000
    addu       $t1, $t0, $t3
    addiu      $t1, $t1, -0x10
  .L80096D48:
    cache      0x01, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L80096D48
    addiu     $t0, $t0, (0x80000010 & 0xFFFF)
    jr         $ra
    nop
endlabel osInvalDCache
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
