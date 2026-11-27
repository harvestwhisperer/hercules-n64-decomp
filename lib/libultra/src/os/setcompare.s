.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osSetCompare, 0xC

glabel __osSetCompare
    mtc0       $a0, $11 /* handwritten instruction */
    jr         $ra
    nop
endlabel __osSetCompare
    nop
