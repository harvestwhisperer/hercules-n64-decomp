.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching osMapTLBRdb, 0x58

glabel osMapTLBRdb
    mfc0       $t0, $10 /* handwritten instruction */
    addiu      $t1, $zero, 0x1F
    mtc0       $t1, $0 /* handwritten instruction */
    mtc0       $zero, $5 /* handwritten instruction */
    addiu      $t2, $zero, 0x17
    lui        $t1, (0xC0000000 >> 16)
    mtc0       $t1, $10 /* handwritten instruction */
    lui        $t1, (0x80000000 >> 16)
    srl        $t3, $t1, 6
    or         $t3, $t3, $t2
    mtc0       $t3, $2 /* handwritten instruction */
    addiu      $t1, $zero, 0x1
    mtc0       $t1, $3 /* handwritten instruction */
    nop
    tlbwi /* handwritten instruction */
    nop
    nop
    nop
    nop
    mtc0       $t0, $10 /* handwritten instruction */
    jr         $ra
    nop
endlabel osMapTLBRdb
    nop
    nop
