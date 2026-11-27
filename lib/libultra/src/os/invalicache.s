.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osInvalICache, 0x74

glabel osInvalICache
    blez       $a1, .L800982A8
    nop
    addiu      $t3, $zero, 0x4000
    sltu       $at, $a1, $t3
    beqz       $at, .L800982B0
    nop
    addu       $t0, $a0, $zero
    addu       $t1, $a0, $a1
    sltu       $at, $t0, $t1
    beqz       $at, .L800982A8
    nop
    addiu      $t1, $t1, -0x20
    andi       $t2, $t0, 0x1F
    subu       $t0, $t0, $t2
  .L80098298:
    cache      0x10, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L80098298
    addiu     $t0, $t0, 0x20
  .L800982A8:
    jr         $ra
    nop
  .L800982B0:
    lui        $t0, 0x8000
    addu       $t1, $t0, $t3
    addiu      $t1, $t1, -0x20
  .L800982BC:
    cache      0x00, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L800982BC
    addiu     $t0, $t0, (0x80000020 & 0xFFFF)
    jr         $ra
    nop
endlabel osInvalICache
    nop
    nop
    nop
