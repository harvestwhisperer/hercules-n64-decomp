.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

nonmatching __osSetFpcCsr, 0x10

glabel __osSetFpcCsr
    cfc1       $v0, $31
    ctc1       $a0, $31
    jr         $ra
    nop
endlabel __osSetFpcCsr
