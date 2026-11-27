.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osWritebackDCache, 0x74

glabel osWritebackDCache
    blez       $a1, .L80098348
    nop
    addiu      $t3, $zero, 0x2000
    sltu       $at, $a1, $t3
    beqz       $at, .L80098350
    nop
    addu       $t0, $a0, $zero
    addu       $t1, $a0, $a1
    sltu       $at, $t0, $t1
    beqz       $at, .L80098348
    nop
    addiu      $t1, $t1, -0x10
    andi       $t2, $t0, 0xF
    subu       $t0, $t0, $t2
  .L80098338:
    cache      0x19, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L80098338
    addiu     $t0, $t0, 0x10
  .L80098348:
    jr         $ra
    nop
  .L80098350:
    lui        $t0, 0x8000
    addu       $t1, $t0, $t3
    addiu      $t1, $t1, -0x10
  .L8009835C:
    cache      0x01, 0x0($t0) /* handwritten instruction */
    sltu       $at, $t0, $t1
    bnez       $at, .L8009835C
    addiu     $t0, $t0, (0x80000010 & 0xFFFF)
    jr         $ra
    nop
endlabel osWritebackDCache
    nop
    nop
    nop
