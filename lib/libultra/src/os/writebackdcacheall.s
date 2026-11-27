.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osWritebackDCacheAll, 0x28

glabel osWritebackDCacheAll
    lui        $t0, 0x8000
    addiu      $t2, $zero, 0x2000
    addu       $t1, $t0, $t2
    addiu      $t1, $t1, -0x10
  .L80096E70:
    cache      0x01, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L80096E70
    addiu     $t0, $t0, (0x80000010 & 0xFFFF)
    jr         $ra
    nop
endlabel osWritebackDCacheAll
    nop
    nop
