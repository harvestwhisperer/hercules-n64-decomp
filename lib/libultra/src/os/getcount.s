.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osGetCount, 0xC

glabel osGetCount
    mfc0       $v0, $9 /* handwritten instruction */
    jr         $ra
    nop
endlabel osGetCount
    nop
