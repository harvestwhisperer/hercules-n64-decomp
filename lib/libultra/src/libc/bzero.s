.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

nonmatching bzero, 0xA0

glabel bzero
    negu       $v1, $a0
    slti       $at, $a1, 0xC
    bnez       $at, .L800A7450
    nop
    andi       $v1, $v1, 0x3
    beqz       $v1, .L800A73F4
    subu      $a1, $a1, $v1
    swl        $zero, 0x0($a0)
    addu       $a0, $a0, $v1
  .L800A73F4:
    addiu      $at, $zero, -0x20
    and        $a3, $a1, $at
    beqz       $a3, .L800A7430
    subu      $a1, $a1, $a3
    addu       $a3, $a3, $a0
  .L800A7408:
    sw         $zero, 0x0($a0)
    sw         $zero, 0x4($a0)
    sw         $zero, 0x8($a0)
    sw         $zero, 0xC($a0)
    addiu      $a0, $a0, 0x20
    sw         $zero, -0x10($a0)
    sw         $zero, -0xC($a0)
    sw         $zero, -0x8($a0)
    bne        $a0, $a3, .L800A7408
    sw        $zero, -0x4($a0)
  .L800A7430:
    addiu      $at, $zero, -0x4
    and        $a3, $a1, $at
    beqz       $a3, .L800A7450
    subu      $a1, $a1, $a3
    addu       $a3, $a3, $a0
  .L800A7444:
    addiu      $a0, $a0, 0x4
    bne        $a0, $a3, .L800A7444
    sw        $zero, -0x4($a0)
  .L800A7450:
    blez       $a1, .L800A7468
    nop
    addu       $a1, $a1, $a0
  .L800A745C:
    addiu      $a0, $a0, 0x1
    bne        $a0, $a1, .L800A745C
    sb        $zero, -0x1($a0)
  .L800A7468:
    jr         $ra
    nop
endlabel bzero
