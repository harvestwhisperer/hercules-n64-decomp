.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching func_80008FD0, 0x70

glabel func_80008FD0
    mtc0       $k0, $30 /* handwritten instruction */
    lui        $k0, %hi(func_8000913C) /* handwritten instruction */
    addiu      $k0, $k0, %lo(func_8000913C) /* handwritten instruction */
    jr         $k0
    nop
  .L80008FE4:
    nop
    nop
    nop
    nop
    nop
    lui        $k0, (0x80000194 >> 16) /* handwritten instruction */
    ori        $k0, $k0, (0x80000194 & 0xFFFF) /* handwritten instruction */
    jr         $k0
    nop
    mtc0       $k0, $30 /* handwritten instruction */
    lui        $k0, %hi(func_8000913C) /* handwritten instruction */
    addiu      $k0, $k0, %lo(func_8000913C) /* handwritten instruction */
    jr         $k0
    nop
  alabel D_8000901C
    nop
    nop
    nop
    nop
    nop
    lui        $k0, (0x80000014 >> 16) /* handwritten instruction */
    ori        $k0, $k0, (0x80000014 & 0xFFFF) /* handwritten instruction */
    jr         $k0
    nop
endlabel func_80008FD0

/* Handwritten function */
nonmatching host_iface_subinit, 0xAC

glabel host_iface_subinit
    addi       $sp, $sp, -0x8 /* handwritten instruction */
    sw         $ra, 0x0($sp)
    lui        $t0, %hi(func_80008FD0)
    addiu      $t0, $t0, %lo(func_80008FD0)
    lui        $t1, %hi(.L80008FE4)
    addiu      $t1, $t1, %lo(.L80008FE4)
    lui        $t2, (0x80000180 >> 16)
    ori        $t2, $t2, (0x80000180 & 0xFFFF)
    lui        $t3, %hi(.L80008FE4)
    addiu      $t3, $t3, %lo(.L80008FE4)
  .L80009068:
    lw         $t4, 0x0($t2)
    lw         $t5, 0x0($t0)
    addiu      $t0, $t0, 0x4
    sw         $t4, 0x0($t1)
    addiu      $t1, $t1, 0x4
    sw         $t5, 0x0($t2)
    bne        $t0, $t3, .L80009068
    addiu     $t2, $t2, 0x4
    lui        $t0, %hi(func_80008FD0 + 0x38)
    addiu      $t0, $t0, %lo(func_80008FD0 + 0x38)
    lui        $t1, %hi(D_8000901C)
    addiu      $t1, $t1, %lo(D_8000901C)
    lui        $t2, %hi(D_80000000)
    lui        $t3, %hi(D_8000901C)
    addiu      $t3, $t3, %lo(D_8000901C)
  .L800090A4:
    lw         $t4, %lo(D_80000000)($t2)
    lw         $t5, 0x0($t0)
    addiu      $t0, $t0, 0x4
    sw         $t4, 0x0($t1)
    addiu      $t1, $t1, 0x4
    sw         $t5, %lo(D_80000000)($t2)
    bne        $t0, $t3, .L800090A4
    addiu     $t2, $t2, %lo(D_80000004)
    jal        func_800090EC
    nop
    jal        func_80009108
    nop
    addiu      $t0, $zero, -0x802
    lui        $at, %hi(D_800BC308)
    sw         $t0, %lo(D_800BC308)($at)
    lw         $ra, 0x0($sp)
    jr         $ra
    addi      $sp, $sp, 0x8 /* handwritten instruction */
endlabel host_iface_subinit

/* Handwritten function */
nonmatching func_800090EC, 0x1C

glabel func_800090EC
    lui        $t0, 0x8000
    addiu      $t1, $t0, (0x80001FF0 & 0xFFFF)
  .L800090F4:
    cache      0x01, 0x0($t0) /* handwritten instruction */
    bne        $t0, $t1, .L800090F4
    addiu     $t0, $t0, 0x10
    jr         $ra
    nop
endlabel func_800090EC

/* Handwritten function */
nonmatching func_80009108, 0x1C

glabel func_80009108
    lui        $t0, 0x8000
    addiu      $t1, $t0, (0x80003FE0 & 0xFFFF)
  .L80009110:
    cache      0x00, 0x0($t0) /* handwritten instruction */
    bne        $t0, $t1, .L80009110
    addiu     $t0, $t0, 0x20
    jr         $ra
    nop
endlabel func_80009108

/* Handwritten function */
nonmatching int_mask_get, 0xC

glabel int_mask_get
    mfc0       $v0, $12 /* handwritten instruction */
    jr         $ra
    nop
endlabel int_mask_get

/* Handwritten function */
nonmatching int_mask_set, 0xC

glabel int_mask_set
    mtc0       $a0, $12 /* handwritten instruction */
    jr         $ra
    nop
endlabel int_mask_set

/* Handwritten function */
nonmatching func_8000913C, 0x34C

glabel func_8000913C
    lui        $k0, %hi(host_context) /* handwritten instruction */
    addiu      $k0, $k0, %lo(host_context) /* handwritten instruction */
    sd         $at, 0x328($k0) /* handwritten instruction */
    sd         $v0, 0x330($k0) /* handwritten instruction */
    mfc0       $at, $13 /* handwritten instruction */
    lw         $v0, 0x338($k0) /* handwritten instruction */
    srl        $at, $at, 2
    andi       $at, $at, 0x1F
    beqz       $at, .L80009180
    srlv      $v0, $v0, $at
    andi       $v0, $v0, 0x1
    bnez       $v0, .L8000919C
    nop
  .L80009170:
    ld         $at, 0x328($k0) /* handwritten instruction */
    ld         $v0, 0x330($k0) /* handwritten instruction */
    bgez       $zero, .L80008FE4
    nop
  .L80009180:
    mfc0       $at, $13 /* handwritten instruction */
    nop
    andi       $at, $at, 0x800
    beqz       $at, .L80009170
    nop
    bgez       $zero, .L800091D4
    nop
  .L8000919C:
    addiu      $v0, $zero, 0x9
    bne        $at, $v0, .L800091CC
    nop
    mfc0       $v0, $14 /* handwritten instruction */
    nop
    lw         $v0, 0x0($v0)
    nop
    srl        $v0, $v0, 6
    addiu      $at, $v0, -0x400
    bgez       $at, .L80009398
    nop
  .L800091C8:
    addiu      $at, $zero, 0x9
  .L800091CC:
    sb         $at, 0x320($k0) /* handwritten instruction */
    sb         $zero, 0x322($k0) /* handwritten instruction */
  .L800091D4:
    addiu      $at, $zero, 0x1
    sw         $at, 0x33C($k0) /* handwritten instruction */
    ld         $at, 0x328($k0) /* handwritten instruction */
    ld         $v0, 0x330($k0) /* handwritten instruction */
    sd         $ra, 0xF8($k0) /* handwritten instruction */
    jal        func_8000954C
    nop
    lui        $sp, %hi(D_800BC950)
    addiu      $sp, $sp, %lo(D_800BC950)
    jal        host_monitor_service
    nop
    jal        func_800090EC
    nop
    jal        func_80009108
    nop
    lui        $k0, %hi(host_context) /* handwritten instruction */
    addiu      $k0, $k0, %lo(host_context) /* handwritten instruction */
    addiu      $at, $zero, 0x1
    sb         $at, 0x320($k0) /* handwritten instruction */
    ld         $t0, 0x108($k0) /* handwritten instruction */
    nop
    mthi       $t0
    ld         $t0, 0x100($k0) /* handwritten instruction */
    nop
    mtlo       $t0
    ld         $t0, 0x178($k0) /* handwritten instruction */
    nop
    mtc0       $t0, $12 /* handwritten instruction */
    ld         $t0, 0x110($k0) /* handwritten instruction */
    nop
    mtc0       $t0, $14 /* handwritten instruction */
    ld         $t0, 0xD0($k0) /* handwritten instruction */
    mtc0       $t0, $30 /* handwritten instruction */
    ld         $t0, 0x178($k0) /* handwritten instruction */
    lui        $t1, (0x20000000 >> 16)
    and        $t1, $t1, $t0
    beqz       $t1, .L80009314
    nop
    lw         $t0, 0x318($k0) /* handwritten instruction */
    nop
    ctc1       $t0, $0
    lw         $t0, 0x31C($k0) /* handwritten instruction */
    nop
    ctc1       $t0, $31
    ldc1       $fv0, 0x218($k0)
    ldc1       $fv1, 0x228($k0)
    ldc1       $ft0, 0x238($k0)
    ldc1       $ft1, 0x248($k0)
    ldc1       $ft2, 0x258($k0)
    ldc1       $ft3, 0x268($k0)
    ldc1       $fa0, 0x278($k0)
    ldc1       $fa1, 0x288($k0)
    ldc1       $ft4, 0x298($k0)
    ldc1       $ft5, 0x2A8($k0)
    ldc1       $fs0, 0x2B8($k0)
    ldc1       $fs1, 0x2C8($k0)
    ldc1       $fs2, 0x2D8($k0)
    ldc1       $fs3, 0x2E8($k0)
    ldc1       $fs4, 0x2F8($k0)
    ldc1       $fs5, 0x308($k0)
    lui        $t1, (0x4000000 >> 16)
    and        $t1, $t1, $t0
    beqz       $t1, .L80009314
    nop
    ldc1       $fv0f, 0x220($k0)
    ldc1       $fv1f, 0x230($k0)
    ldc1       $ft0f, 0x240($k0)
    ldc1       $ft1f, 0x250($k0)
    ldc1       $ft2f, 0x260($k0)
    ldc1       $ft3f, 0x270($k0)
    ldc1       $fa0f, 0x280($k0)
    ldc1       $fa1f, 0x290($k0)
    ldc1       $ft4f, 0x2A0($k0)
    ldc1       $ft5f, 0x2B0($k0)
    ldc1       $fs0f, 0x2C0($k0)
    ldc1       $fs1f, 0x2D0($k0)
    ldc1       $fs2f, 0x2E0($k0)
    ldc1       $fs3f, 0x2F0($k0)
    ldc1       $fs4f, 0x300($k0)
    ldc1       $fs5f, 0x310($k0)
  .L80009314:
    ld         $at, 0x8($k0) /* handwritten instruction */
    ld         $v0, 0x10($k0) /* handwritten instruction */
    ld         $v1, 0x18($k0) /* handwritten instruction */
    ld         $a0, 0x20($k0) /* handwritten instruction */
    ld         $a1, 0x28($k0) /* handwritten instruction */
    ld         $a2, 0x30($k0) /* handwritten instruction */
    ld         $a3, 0x38($k0) /* handwritten instruction */
    ld         $t0, 0x40($k0) /* handwritten instruction */
    ld         $t1, 0x48($k0) /* handwritten instruction */
    ld         $t2, 0x50($k0) /* handwritten instruction */
    ld         $t3, 0x58($k0) /* handwritten instruction */
    ld         $t4, 0x60($k0) /* handwritten instruction */
    ld         $t5, 0x68($k0) /* handwritten instruction */
    ld         $t6, 0x70($k0) /* handwritten instruction */
    ld         $t7, 0x78($k0) /* handwritten instruction */
    ld         $s0, 0x80($k0) /* handwritten instruction */
    ld         $s1, 0x88($k0) /* handwritten instruction */
    ld         $s2, 0x90($k0) /* handwritten instruction */
    ld         $s3, 0x98($k0) /* handwritten instruction */
    ld         $s4, 0xA0($k0) /* handwritten instruction */
    ld         $s5, 0xA8($k0) /* handwritten instruction */
    ld         $s6, 0xB0($k0) /* handwritten instruction */
    ld         $s7, 0xB8($k0) /* handwritten instruction */
    ld         $t8, 0xC0($k0) /* handwritten instruction */
    ld         $t9, 0xC8($k0) /* handwritten instruction */
    ld         $k1, 0xD8($k0) /* handwritten instruction */
    ld         $gp, 0xE0($k0) /* handwritten instruction */
    ld         $sp, 0xE8($k0) /* handwritten instruction */
    ld         $fp, 0xF0($k0) /* handwritten instruction */
    ld         $ra, 0xF8($k0) /* handwritten instruction */
    sw         $zero, 0x33C($k0) /* handwritten instruction */
    mfc0       $k0, $30 /* handwritten instruction */
    eret /* handwritten instruction */
  .L80009398:
    addiu      $at, $v0, -0x40A
    bgez       $at, .L800091C8
    nop
    lui        $at, %hi(jtbl_800093C8)
    addiu      $at, $at, %lo(jtbl_800093C8)
    addiu      $v0, $v0, -0x400
    sll        $v0, $v0, 2
    addu       $v0, $v0, $at
    lw         $v0, 0x0($v0)
    nop
    jr         $v0
    nop
  jtbl_800093C8:
    .word .L800093EC
    .word .L80009444
    .word .L80009450
    .word .L800091C8
    .word .L8000945C
    .word .L80009464
    .word .L800094F4
    .word .L80009500
    .word .L8000951C
  .L800093EC:
    lw         $at, 0x33C($k0) /* handwritten instruction */
    nop
    bnez       $at, .L8000952C
    nop
    addiu      $at, $zero, 0x64
  .L80009400:
    bnez       $at, .L80009400
    addi      $at, $at, -0x1 /* handwritten instruction */
    lui        $at, %hi(PI_STATUS_REG)
    ori        $at, $at, %lo(PI_STATUS_REG)
  .L80009410:
    lw         $v0, 0x0($at)
    nop
    andi       $v0, $v0, 0x3
    bnez       $v0, .L80009410
    nop
    lui        $at, (0xB1FFFFF0 >> 16)
    ori        $at, $at, (0xB1FFFFF0 & 0xFFFF)
    lw         $at, 0x0($at)
    nop
    beqz       $at, .L8000952C
    nop
    bgez       $zero, .L800091D4
    nop
  .L80009444:
    addiu      $at, $zero, -0x1
    j          .L800091CC
    nop
  .L80009450:
    addiu      $at, $zero, -0x1
    j          .L800091CC
    nop
  .L8000945C:
    j          .L800091C8
    nop
  .L80009464:
    sd         $v1, 0x18($k0) /* handwritten instruction */
    sd         $a0, 0x20($k0) /* handwritten instruction */
    sd         $ra, 0xF8($k0) /* handwritten instruction */
    bal        func_80009488 /* handwritten instruction */
    nop
    ld         $ra, 0xF8($k0) /* handwritten instruction */
    ld         $a0, 0x20($k0) /* handwritten instruction */
    bgez       $zero, .L8000952C
    ld        $v1, 0x18($k0) /* handwritten instruction */
endlabel func_8000913C

/* Handwritten function */
nonmatching func_80009488, 0xC4

glabel func_80009488
    lui        $v1, (0x80000180 >> 16)
    ori        $v1, $v1, (0x80000180 & 0xFFFF)
    lui        $v0, %hi(.L80008FE4)
    addiu      $v0, $v0, %lo(.L80008FE4)
    addi       $a0, $v0, 0x14 /* handwritten instruction */
  .L8000949C:
    lw         $at, 0x0($v0)
    addi       $v0, $v0, 0x4 /* handwritten instruction */
    sw         $at, 0x0($v1)
    addi       $v1, $v1, 0x4 /* handwritten instruction */
    bne        $v0, $a0, .L8000949C
    nop
    lui        $v1, %hi(D_80000000)
    lui        $v0, %hi(D_8000901C)
    addiu      $v0, $v0, %lo(D_8000901C)
    addi       $a0, $v0, 0x14 /* handwritten instruction */
  .L800094C4:
    lw         $at, 0x0($v0)
    addi       $v0, $v0, 0x4 /* handwritten instruction */
    sw         $at, %lo(D_80000000)($v1)
    addi       $v1, $v1, %lo(D_80000004) /* handwritten instruction */
    bne        $v0, $a0, .L800094C4
    nop
    jal        func_800090EC
    nop
    jal        func_80009108
    nop
    jr         $ra
    nop
  .L800094F4:
    sw         $a0, 0x338($k0) /* handwritten instruction */
    j          .L8000952C
    nop
  .L80009500:
    mfc0       $at, $14 /* handwritten instruction */
    nop
    addiu      $at, $at, 0x4
    mtc0       $at, $14 /* handwritten instruction */
    addiu      $at, $zero, 0x0
    j          .L800091CC
    nop
  .L8000951C:
    lui        $v0, %hi(host_iface_init)
    addiu      $v0, $v0, %lo(host_iface_init)
    j          .L8000952C
    nop
  .L8000952C:
    mfc0       $at, $14 /* handwritten instruction */
    nop
    addiu      $at, $at, 0x4
    mtc0       $at, $14 /* handwritten instruction */
    ld         $at, 0x328($k0) /* handwritten instruction */
    ld         $v0, 0x330($k0) /* handwritten instruction */
    mfc0       $k0, $30 /* handwritten instruction */
    eret /* handwritten instruction */
endlabel func_80009488

/* Handwritten function */
nonmatching func_8000954C, 0x300

glabel func_8000954C
    sd         $zero, 0x0($k0) /* handwritten instruction */
    sd         $at, 0x8($k0) /* handwritten instruction */
    sd         $v0, 0x10($k0) /* handwritten instruction */
    sd         $v1, 0x18($k0) /* handwritten instruction */
    sd         $a0, 0x20($k0) /* handwritten instruction */
    sd         $a1, 0x28($k0) /* handwritten instruction */
    sd         $a2, 0x30($k0) /* handwritten instruction */
    sd         $a3, 0x38($k0) /* handwritten instruction */
    sd         $t0, 0x40($k0) /* handwritten instruction */
    sd         $t1, 0x48($k0) /* handwritten instruction */
    sd         $t2, 0x50($k0) /* handwritten instruction */
    sd         $t3, 0x58($k0) /* handwritten instruction */
    sd         $t4, 0x60($k0) /* handwritten instruction */
    sd         $t5, 0x68($k0) /* handwritten instruction */
    sd         $t6, 0x70($k0) /* handwritten instruction */
    sd         $t7, 0x78($k0) /* handwritten instruction */
    sd         $s0, 0x80($k0) /* handwritten instruction */
    sd         $s1, 0x88($k0) /* handwritten instruction */
    sd         $s2, 0x90($k0) /* handwritten instruction */
    sd         $s3, 0x98($k0) /* handwritten instruction */
    sd         $s4, 0xA0($k0) /* handwritten instruction */
    sd         $s5, 0xA8($k0) /* handwritten instruction */
    sd         $s6, 0xB0($k0) /* handwritten instruction */
    sd         $s7, 0xB8($k0) /* handwritten instruction */
    sd         $t8, 0xC0($k0) /* handwritten instruction */
    sd         $t9, 0xC8($k0) /* handwritten instruction */
    sd         $k1, 0xD8($k0) /* handwritten instruction */
    sd         $gp, 0xE0($k0) /* handwritten instruction */
    sd         $sp, 0xE8($k0) /* handwritten instruction */
    sd         $fp, 0xF0($k0) /* handwritten instruction */
    mfc0       $t0, $30 /* handwritten instruction */
    sd         $t0, 0xD0($k0) /* handwritten instruction */
    mflo       $t0
    sd         $t0, 0x100($k0) /* handwritten instruction */
    mfhi       $t0
    sd         $t0, 0x108($k0) /* handwritten instruction */
    mfc0       $t0, $0 /* handwritten instruction */
    nop
    sd         $t0, 0x118($k0) /* handwritten instruction */
    mfc0       $t0, $1 /* handwritten instruction */
    nop
    sd         $t0, 0x120($k0) /* handwritten instruction */
    mfc0       $t0, $2 /* handwritten instruction */
    nop
    sd         $t0, 0x128($k0) /* handwritten instruction */
    mfc0       $t0, $3 /* handwritten instruction */
    nop
    sd         $t0, 0x130($k0) /* handwritten instruction */
    mfc0       $t0, $4 /* handwritten instruction */
    nop
    sd         $t0, 0x138($k0) /* handwritten instruction */
    mfc0       $t0, $5 /* handwritten instruction */
    nop
    sd         $t0, 0x140($k0) /* handwritten instruction */
    mfc0       $t0, $6 /* handwritten instruction */
    nop
    sd         $t0, 0x148($k0) /* handwritten instruction */
    mfc0       $t0, $7 /* handwritten instruction */
    nop
    sd         $t0, 0x150($k0) /* handwritten instruction */
    mfc0       $t0, $8 /* handwritten instruction */
    nop
    sd         $t0, 0x158($k0) /* handwritten instruction */
    mfc0       $t0, $9 /* handwritten instruction */
    nop
    sd         $t0, 0x160($k0) /* handwritten instruction */
    mfc0       $t0, $10 /* handwritten instruction */
    nop
    sd         $t0, 0x168($k0) /* handwritten instruction */
    mfc0       $t0, $11 /* handwritten instruction */
    nop
    sd         $t0, 0x170($k0) /* handwritten instruction */
    mfc0       $t0, $12 /* handwritten instruction */
    nop
    sd         $t0, 0x178($k0) /* handwritten instruction */
    mfc0       $t0, $13 /* handwritten instruction */
    nop
    sd         $t0, 0x180($k0) /* handwritten instruction */
    mfc0       $t0, $14 /* handwritten instruction */
    nop
    sd         $t0, 0x188($k0) /* handwritten instruction */
    mfc0       $t0, $15 /* handwritten instruction */
    nop
    sd         $t0, 0x190($k0) /* handwritten instruction */
    mfc0       $t0, $16 /* handwritten instruction */
    nop
    sd         $t0, 0x198($k0) /* handwritten instruction */
    mfc0       $t0, $17 /* handwritten instruction */
    nop
    sd         $t0, 0x1A0($k0) /* handwritten instruction */
    mfc0       $t0, $18 /* handwritten instruction */
    nop
    sd         $t0, 0x1A8($k0) /* handwritten instruction */
    mfc0       $t0, $19 /* handwritten instruction */
    nop
    sd         $t0, 0x1B0($k0) /* handwritten instruction */
    mfc0       $t0, $20 /* handwritten instruction */
    nop
    sd         $t0, 0x1B8($k0) /* handwritten instruction */
    mfc0       $t0, $21 /* handwritten instruction */
    nop
    sd         $t0, 0x1C0($k0) /* handwritten instruction */
    mfc0       $t0, $22 /* handwritten instruction */
    nop
    sd         $t0, 0x1C8($k0) /* handwritten instruction */
    mfc0       $t0, $23 /* handwritten instruction */
    nop
    sd         $t0, 0x1D0($k0) /* handwritten instruction */
    mfc0       $t0, $24 /* handwritten instruction */
    nop
    sd         $t0, 0x1D8($k0) /* handwritten instruction */
    mfc0       $t0, $25 /* handwritten instruction */
    nop
    sd         $t0, 0x1E0($k0) /* handwritten instruction */
    mfc0       $t0, $26 /* handwritten instruction */
    nop
    sd         $t0, 0x1E8($k0) /* handwritten instruction */
    mfc0       $t0, $27 /* handwritten instruction */
    nop
    sd         $t0, 0x1F0($k0) /* handwritten instruction */
    mfc0       $t0, $28 /* handwritten instruction */
    nop
    sd         $t0, 0x1F8($k0) /* handwritten instruction */
    mfc0       $t0, $29 /* handwritten instruction */
    nop
    sd         $t0, 0x200($k0) /* handwritten instruction */
    mfc0       $t0, $30 /* handwritten instruction */
    nop
    sd         $t0, 0x208($k0) /* handwritten instruction */
    mfc0       $t0, $31 /* handwritten instruction */
    nop
    sd         $t0, 0x210($k0) /* handwritten instruction */
    ld         $t0, 0x178($k0) /* handwritten instruction */
    lui        $t1, (0x20000000 >> 16)
    and        $t1, $t1, $t0
    beqz       $t1, .L80009818
    nop
    cfc1       $t0, $0
    nop
    sw         $t0, 0x318($k0) /* handwritten instruction */
    cfc1       $t0, $31
    nop
    sw         $t0, 0x31C($k0) /* handwritten instruction */
    sdc1       $fv0, 0x218($k0)
    sdc1       $fv1, 0x228($k0)
    sdc1       $ft0, 0x238($k0)
    sdc1       $ft1, 0x248($k0)
    sdc1       $ft2, 0x258($k0)
    sdc1       $ft3, 0x268($k0)
    sdc1       $fa0, 0x278($k0)
    sdc1       $fa1, 0x288($k0)
    sdc1       $ft4, 0x298($k0)
    sdc1       $ft5, 0x2A8($k0)
    sdc1       $fs0, 0x2B8($k0)
    sdc1       $fs1, 0x2C8($k0)
    sdc1       $fs2, 0x2D8($k0)
    sdc1       $fs3, 0x2E8($k0)
    sdc1       $fs4, 0x2F8($k0)
    sdc1       $fs5, 0x308($k0)
    lui        $t1, (0x4000000 >> 16)
    and        $t1, $t1, $t0
    beqz       $t1, .L80009818
    nop
    sdc1       $fv0f, 0x220($k0)
    sdc1       $fv1f, 0x230($k0)
    sdc1       $ft0f, 0x240($k0)
    sdc1       $ft1f, 0x250($k0)
    sdc1       $ft2f, 0x260($k0)
    sdc1       $ft3f, 0x270($k0)
    sdc1       $fa0f, 0x280($k0)
    sdc1       $fa1f, 0x290($k0)
    sdc1       $ft4f, 0x2A0($k0)
    sdc1       $ft5f, 0x2B0($k0)
    sdc1       $fs0f, 0x2C0($k0)
    sdc1       $fs1f, 0x2D0($k0)
    sdc1       $fs2f, 0x2E0($k0)
    sdc1       $fs3f, 0x2F0($k0)
    sdc1       $fs4f, 0x300($k0)
    sdc1       $fs5f, 0x310($k0)
  .L80009818:
    ld         $t0, 0x178($k0) /* handwritten instruction */
    nop
    andi       $t0, $t0, 0x4
    bnez       $t0, .L80009838
    nop
    ld         $t0, 0x188($k0) /* handwritten instruction */
    j          .L80009840
    nop
  .L80009838:
    ld         $t0, 0x208($k0) /* handwritten instruction */
    nop
  .L80009840:
    sd         $t0, 0x110($k0) /* handwritten instruction */
    jr         $ra
    nop
endlabel func_8000954C
    nop
