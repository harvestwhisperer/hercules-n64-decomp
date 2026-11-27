.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osGetSR, 0xC

glabel __osGetSR
    mfc0       $v0, $12 /* handwritten instruction */
    jr         $ra
    nop
endlabel __osGetSR
    nop
