.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osSetIntMask, 0xA0

glabel osSetIntMask
    mfc0       $t4, $12 /* handwritten instruction */
    andi       $v0, $t4, 0xFF01
    lui        $t0, %hi(D_800BAC70)
    addiu      $t0, $t0, %lo(D_800BAC70)
    lw         $t3, 0x0($t0)
    addiu      $at, $zero, -0x1
    xor        $t0, $t3, $at
    andi       $t0, $t0, 0xFF00
    or         $v0, $v0, $t0
    lui        $t2, %hi(MI_INTR_MASK_REG)
    lw         $t2, %lo(MI_INTR_MASK_REG)($t2)
    beqz       $t2, .L80096E04
    srl       $t1, $t3, 16
    addiu      $at, $zero, -0x1
    xor        $t1, $t1, $at
    andi       $t1, $t1, 0x3F
    or         $t2, $t2, $t1
  .L80096E04:
    sll        $t2, $t2, 16
    or         $v0, $v0, $t2
    lui        $at, (0x3F0000 >> 16)
    and        $t0, $a0, $at
    and        $t0, $t0, $t3
    srl        $t0, $t0, 15
    lui        $t2, %hi(D_80007D00)
    addu       $t2, $t2, $t0
    lhu        $t2, %lo(D_80007D00)($t2)
    lui        $at, %hi(MI_INTR_MASK_REG)
    sw         $t2, %lo(MI_INTR_MASK_REG)($at)
    andi       $t0, $a0, 0xFF01
    andi       $t1, $t3, 0xFF00
    and        $t0, $t0, $t1
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $t4, $t4, $at
    or         $t4, $t4, $t0
    mtc0       $t4, $12 /* handwritten instruction */
    nop
    nop
    jr         $ra
    nop
endlabel osSetIntMask
