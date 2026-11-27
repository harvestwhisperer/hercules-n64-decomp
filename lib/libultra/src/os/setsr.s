.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osSetSR, 0x10

glabel __osSetSR
    mtc0       $a0, $12 /* handwritten instruction */
    nop
    jr         $ra
    nop
endlabel __osSetSR
