.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osDisableInt, 0x20

glabel __osDisableInt
    mfc0       $t0, $12 /* handwritten instruction */
    addiu      $at, $zero, -0x2
    and        $t1, $t0, $at
    mtc0       $t1, $12 /* handwritten instruction */
    andi       $v0, $t0, 0x1
    nop
    jr         $ra
    nop
endlabel __osDisableInt

/* Handwritten function */
nonmatching __osRestoreInt, 0x1C

glabel __osRestoreInt
    mfc0       $t0, $12 /* handwritten instruction */
    or         $t0, $t0, $a0
    mtc0       $t0, $12 /* handwritten instruction */
    nop
    nop
    jr         $ra
    nop
endlabel __osRestoreInt
    nop
