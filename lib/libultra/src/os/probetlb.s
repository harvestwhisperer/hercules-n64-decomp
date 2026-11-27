.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osProbeTLB, 0xB8

glabel __osProbeTLB
    mfc0       $t0, $10 /* handwritten instruction */
    andi       $t1, $t0, 0xFF
    addiu      $at, $zero, -0x2000
    and        $t2, $a0, $at
    or         $t1, $t1, $t2
    mtc0       $t1, $10 /* handwritten instruction */
    nop
    nop
    nop
    tlbp /* handwritten instruction */
    nop
    nop
    mfc0       $t3, $0 /* handwritten instruction */
    lui        $at, (0x80000000 >> 16)
    and        $t3, $t3, $at
    bnez       $t3, .L800990F8
    nop
    tlbr /* handwritten instruction */
    nop
    nop
    nop
    mfc0       $t3, $5 /* handwritten instruction */
    addi       $t3, $t3, 0x2000 /* handwritten instruction */
    srl        $t3, $t3, 1
    and        $t4, $t3, $a0
    bnez       $t4, .L800990C8
    addi      $t3, $t3, -0x1 /* handwritten instruction */
    mfc0       $v0, $2 /* handwritten instruction */
    b          .L800990CC
    nop
  .L800990C8:
    mfc0       $v0, $3 /* handwritten instruction */
  .L800990CC:
    andi       $t5, $v0, 0x2
    beqz       $t5, .L800990F8
    nop
    lui        $at, (0x3FFFFFC0 >> 16)
    ori        $at, $at, (0x3FFFFFC0 & 0xFFFF)
    and        $v0, $v0, $at
    sll        $v0, $v0, 6
    and        $t5, $a0, $t3
    add        $v0, $v0, $t5 /* handwritten instruction */
    b          .L800990FC
    nop
  .L800990F8:
    addiu      $v0, $zero, -0x1
  .L800990FC:
    mtc0       $t0, $10 /* handwritten instruction */
    jr         $ra
    nop
endlabel __osProbeTLB
    nop
    nop
