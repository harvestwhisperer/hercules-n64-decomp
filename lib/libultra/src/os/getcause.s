.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osGetCause, 0xC

glabel __osGetCause
    mfc0       $v0, $13 /* handwritten instruction */
    jr         $ra
    nop
endlabel __osGetCause
    nop
