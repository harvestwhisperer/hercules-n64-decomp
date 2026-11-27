.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching bcopy, 0x31C

glabel bcopy
    beqz       $a2, .L800A7120
    addu      $a3, $a1, $zero
    beq        $a0, $a1, .L800A7120
    nop
    slt        $at, $a1, $a0
    bnez       $at, .L800A70E4
    nop
    add        $v0, $a0, $a2 /* handwritten instruction */
    slt        $at, $a1, $v0
    beqz       $at, .L800A70E4
    nop
    b          .L800A7250
    nop
  .L800A70E4:
    slti       $at, $a2, 0x10
    bnez       $at, .L800A7100
    nop
    andi       $v0, $a0, 0x3
    andi       $v1, $a1, 0x3
    beq        $v0, $v1, .L800A7128
    nop
  .L800A7100:
    beqz       $a2, .L800A7120
    nop
    addu       $v1, $a0, $a2
  .L800A710C:
    lb         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x1
    sb         $v0, 0x0($a1)
    bne        $a0, $v1, .L800A710C
    addiu     $a1, $a1, 0x1
  .L800A7120:
    jr         $ra
    addu      $v0, $a3, $zero
  .L800A7128:
    beqz       $v0, .L800A7194
    nop
    addiu      $at, $zero, 0x1
    beq        $v0, $at, .L800A7178
    nop
    addiu      $at, $zero, 0x2
    beq        $v0, $at, .L800A7160
    nop
    lb         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x1
    sb         $v0, 0x0($a1)
    addiu      $a1, $a1, 0x1
    b          .L800A7194
    addiu     $a2, $a2, -0x1
  .L800A7160:
    lh         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x2
    sh         $v0, 0x0($a1)
    addiu      $a1, $a1, 0x2
    b          .L800A7194
    addiu     $a2, $a2, -0x2
  .L800A7178:
    lb         $v0, 0x0($a0)
    lh         $v1, 0x1($a0)
    addiu      $a0, $a0, 0x3
    sb         $v0, 0x0($a1)
    sh         $v1, 0x1($a1)
    addiu      $a1, $a1, 0x3
    addiu      $a2, $a2, -0x3
  .L800A7194:
    slti       $at, $a2, 0x20
    bnez       $at, .L800A71F0
    nop
    lw         $v0, 0x0($a0)
    lw         $v1, 0x4($a0)
    lw         $t0, 0x8($a0)
    lw         $t1, 0xC($a0)
    lw         $t2, 0x10($a0)
    lw         $t3, 0x14($a0)
    lw         $t4, 0x18($a0)
    lw         $t5, 0x1C($a0)
    addiu      $a0, $a0, 0x20
    sw         $v0, 0x0($a1)
    sw         $v1, 0x4($a1)
    sw         $t0, 0x8($a1)
    sw         $t1, 0xC($a1)
    sw         $t2, 0x10($a1)
    sw         $t3, 0x14($a1)
    sw         $t4, 0x18($a1)
    sw         $t5, 0x1C($a1)
    addiu      $a1, $a1, 0x20
    b          .L800A7194
    addiu     $a2, $a2, -0x20
  .L800A71F0:
    slti       $at, $a2, 0x10
    bnez       $at, .L800A722C
    nop
    lw         $v0, 0x0($a0)
    lw         $v1, 0x4($a0)
    lw         $t0, 0x8($a0)
    lw         $t1, 0xC($a0)
    addiu      $a0, $a0, 0x10
    sw         $v0, 0x0($a1)
    sw         $v1, 0x4($a1)
    sw         $t0, 0x8($a1)
    sw         $t1, 0xC($a1)
    addiu      $a1, $a1, 0x10
    b          .L800A71F0
    addiu     $a2, $a2, -0x10
  .L800A722C:
    slti       $at, $a2, 0x4
    bnez       $at, .L800A7100
    nop
    lw         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x4
    sw         $v0, 0x0($a1)
    addiu      $a1, $a1, 0x4
    b          .L800A722C
    addiu     $a2, $a2, -0x4
  .L800A7250:
    add        $a0, $a0, $a2 /* handwritten instruction */
    add        $a1, $a1, $a2 /* handwritten instruction */
    slti       $at, $a2, 0x10
    bnez       $at, .L800A7274
    nop
    andi       $v0, $a0, 0x3
    andi       $v1, $a1, 0x3
    beq        $v0, $v1, .L800A72A4
    nop
  .L800A7274:
    beqz       $a2, .L800A7120
    nop
    addiu      $a0, $a0, -0x1
    addiu      $a1, $a1, -0x1
    subu       $v1, $a0, $a2
  .L800A7288:
    lb         $v0, 0x0($a0)
    addiu      $a0, $a0, -0x1
    sb         $v0, 0x0($a1)
    bne        $a0, $v1, .L800A7288
    addiu     $a1, $a1, -0x1
    jr         $ra
    addu      $v0, $a3, $zero
  .L800A72A4:
    beqz       $v0, .L800A7310
    nop
    addiu      $at, $zero, 0x3
    beq        $v0, $at, .L800A72F4
    nop
    addiu      $at, $zero, 0x2
    beq        $v0, $at, .L800A72DC
    nop
    lb         $v0, -0x1($a0)
    addiu      $a0, $a0, -0x1
    sb         $v0, -0x1($a1)
    addiu      $a1, $a1, -0x1
    b          .L800A7310
    addiu     $a2, $a2, -0x1
  .L800A72DC:
    lh         $v0, -0x2($a0)
    addiu      $a0, $a0, -0x2
    sh         $v0, -0x2($a1)
    addiu      $a1, $a1, -0x2
    b          .L800A7310
    addiu     $a2, $a2, -0x2
  .L800A72F4:
    lb         $v0, -0x1($a0)
    lh         $v1, -0x3($a0)
    addiu      $a0, $a0, -0x3
    sb         $v0, -0x1($a1)
    sh         $v1, -0x3($a1)
    addiu      $a1, $a1, -0x3
    addiu      $a2, $a2, -0x3
  .L800A7310:
    slti       $at, $a2, 0x20
    bnez       $at, .L800A736C
    nop
    lw         $v0, -0x4($a0)
    lw         $v1, -0x8($a0)
    lw         $t0, -0xC($a0)
    lw         $t1, -0x10($a0)
    lw         $t2, -0x14($a0)
    lw         $t3, -0x18($a0)
    lw         $t4, -0x1C($a0)
    lw         $t5, -0x20($a0)
    addiu      $a0, $a0, -0x20
    sw         $v0, -0x4($a1)
    sw         $v1, -0x8($a1)
    sw         $t0, -0xC($a1)
    sw         $t1, -0x10($a1)
    sw         $t2, -0x14($a1)
    sw         $t3, -0x18($a1)
    sw         $t4, -0x1C($a1)
    sw         $t5, -0x20($a1)
    addiu      $a1, $a1, -0x20
    b          .L800A7310
    addiu     $a2, $a2, -0x20
  .L800A736C:
    slti       $at, $a2, 0x10
    bnez       $at, .L800A73A8
    nop
    lw         $v0, -0x4($a0)
    lw         $v1, -0x8($a0)
    lw         $t0, -0xC($a0)
    lw         $t1, -0x10($a0)
    addiu      $a0, $a0, -0x10
    sw         $v0, -0x4($a1)
    sw         $v1, -0x8($a1)
    sw         $t0, -0xC($a1)
    sw         $t1, -0x10($a1)
    addiu      $a1, $a1, -0x10
    b          .L800A736C
    addiu     $a2, $a2, -0x10
  .L800A73A8:
    slti       $at, $a2, 0x4
    bnez       $at, .L800A7274
    nop
    lw         $v0, -0x4($a0)
    addiu      $a0, $a0, -0x4
    sw         $v0, -0x4($a1)
    addiu      $a1, $a1, -0x4
    b          .L800A73A8
    addiu     $a2, $a2, -0x4
endlabel bcopy
    nop
