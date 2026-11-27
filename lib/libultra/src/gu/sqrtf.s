.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

nonmatching sqrtf, 0x8

glabel sqrtf
    jr         $ra
    sqrt.s    $fv0, $fa0
endlabel sqrtf
    nop
    nop
