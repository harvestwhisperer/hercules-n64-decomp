/* libultra exception handling (__osException and friends), hand-written. */
.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* Handwritten function */
nonmatching __osExceptionPreamble, 0xD0

glabel __osExceptionPreamble
    lui        $k0, %hi(__osException)
    addiu      $k0, $k0, %lo(__osException)
    jr         $k0
    nop
    sw         $k0, -0x10($sp)
    b          .L80096FB4
    lui       $k0, %hi(D_80096FC0)
    nop
    nop
  .L80096FB4:
    addiu      $k0, $k0, %lo(D_80096FC0)
    jr         $k0
    nop
  alabel D_80096FC0
    mfc0       $k0, $13
    andi       $k0, $k0, 0x7C
    bnez       $k0, .L80096FEC
    srl       $k0, $k0, 2
    mfc0       $k0, $13
    nop
    andi       $k0, $k0, 0x4000
    beqz       $k0, __osException
    nop
    j          .L80097008
    nop
  .L80096FEC:
    sw         $k1, -0x8($sp)
    lui        $k1, %hi(D_80007DC4)
    addiu      $k1, $k1, %lo(D_80007DC4)
    add        $k1, $k1, $k0
    lbu        $k0, 0x0($k1)
    beqz       $k0, __osException
    nop
  .L80097008:
    lui        $k0, %hi(PI_STATUS_REG)
    lw         $k0, %lo(PI_STATUS_REG)($k0)
    nop
    andi       $k0, $k0, 0x3
    bnez       $k0, .L80097008
    nop
    lui        $k0, %hi(D_BFF08004)
    lw         $k0, %lo(D_BFF08004)($k0)
    nop
    andi       $k0, $k0, 0x8
    bnez       $k0, .L80097048
    lui       $k0, (0xBFF00014 >> 16)
    ori        $k0, $k0, (0xBFF00014 & 0xFFFF)
    lw         $k1, -0x8($sp)
    jr         $k0
    addiu     $sp, $sp, -0x60
  .L80097048:
    mfc0       $k0, $14
    lui        $k1, %hi(D_BFF08000)
    sw         $k0, %lo(D_BFF08000)($k1)
    lw         $k1, -0x8($sp)
    lw         $k0, -0x10($sp)
    eret
endlabel __osExceptionPreamble
    nop

/* Handwritten function */
nonmatching __osException, 0x928

glabel __osException
    lui        $k0, %hi(__osThreadSave)
    addiu      $k0, $k0, %lo(__osThreadSave)
    sd         $at, 0x20($k0)
    mfc0       $k1, $12
    sw         $k1, 0x118($k0)
    addiu      $at, $zero, -0x4
    and        $k1, $k1, $at
    mtc0       $k1, $12
    sd         $t0, 0x58($k0)
    sd         $t1, 0x60($k0)
    sd         $t2, 0x68($k0)
    sw         $zero, 0x18($k0)
    mfc0       $t0, $13
    lui        $t2, %hi(__kmc_pt_mode)
    lw         $t2, %lo(__kmc_pt_mode)($t2)
    bnez       $t2, .L80097418
    nop
    andi       $t1, $t0, 0x7C
    addiu      $t2, $zero, 0x0
    bne        $t1, $t2, .L80097418
    nop
    and        $t1, $k1, $t0
    andi       $t2, $t1, 0x4000
    beqz       $t2, .L80097350
    nop
    lui        $t1, (0xC0000008 >> 16)
    ori        $t1, $t1, (0xC0000008 & 0xFFFF)
    sw         $zero, 0x0($t1)
  .L800970D4:
    mfc0       $t0, $13
    andi       $t0, $t0, 0x4000
    bne        $zero, $t0, .L800970D4
    nop
    lui        $t2, (0xC0000000 >> 16)
    lw         $t0, (0xC0000000 & 0xFFFF)($t2)
    srl        $t1, $t0, 26
    andi       $t1, $t1, 0x3F
    addiu      $t2, $zero, 0x10
    beq        $t1, $t2, .L80097200
    nop
    addiu      $t2, $zero, 0xE
    beq        $t1, $t2, .L800972A0
    nop
    addiu      $t2, $zero, 0x14
    beq        $t1, $t2, .L8009719C
    nop
    addiu      $t2, $zero, 0xF
    beq        $t1, $t2, .L800971A8
    nop
    addiu      $t2, $zero, 0x11
    beq        $t1, $t2, .L800971C0
    nop
    addiu      $t2, $zero, 0xD
    beq        $t1, $t2, .L800971D0
    nop
    addiu      $t2, $zero, 0x12
    beq        $t1, $t2, .L800971E0
    nop
    addiu      $t2, $zero, 0x13
    beq        $t1, $t2, .L800971F0
    nop
    addiu      $t2, $zero, 0x15
    beq        $t1, $t2, .L80097168
    nop
    b          .L800973EC
    nop
  .L80097168:
    addiu      $t2, $zero, 0x1
    srl        $t1, $t0, 16
    andi       $t1, $t1, 0xFF
    beq        $t1, $t2, .L8009718C
    nop
    addiu      $t2, $zero, 0xA8
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L8009718C:
    addiu      $t2, $zero, 0xB0
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L8009719C:
    lui        $at, %hi(D_800BAC5C)
    b          .L80097418
    sw        $t0, %lo(D_800BAC5C)($at)
  .L800971A8:
    lui        $t2, (0xFFFFFF >> 16)
    ori        $t2, $t2, (0xFFFFFF & 0xFFFF)
    and        $t1, $t0, $t2
    lui        $at, %hi(D_800BAC54)
    b          .L800973EC
    sw        $t1, %lo(D_800BAC54)($at)
  .L800971C0:
    addiu      $t2, $zero, 0x88
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L800971D0:
    addiu      $t2, $zero, 0x80
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L800971E0:
    addiu      $t2, $zero, 0x90
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L800971F0:
    addiu      $t2, $zero, 0x98
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L80097200:
    srl        $t1, $t0, 24
    andi       $t1, $t1, 0x3
    beq        $zero, $t1, .L800973EC
    nop
    lui        $t2, %hi(D_8017BFF0)
    lw         $t2, %lo(D_8017BFF0)($t2)
    subu       $t2, $t2, $t1
    lui        $at, %hi(D_8017BFF0)
    sw         $t2, %lo(D_8017BFF0)($at)
    sd         $t3, 0x70($k0)
    lui        $t3, %hi(D_8017BFF4)
    lw         $t3, %lo(D_8017BFF4)($t3)
    srl        $t2, $t0, 16
    andi       $t2, $t2, 0xFF
    sb         $t2, 0x0($t3)
    addi       $t3, $t3, 0x1
    addi       $t1, $t1, -0x1
    beq        $zero, $t1, .L80097274
    nop
    srl        $t2, $t0, 8
    andi       $t2, $t2, 0xFF
    sb         $t2, 0x0($t3)
    addi       $t3, $t3, 0x1
    addi       $t1, $t1, -0x1
    beq        $zero, $t1, .L80097274
    nop
    andi       $t0, $t0, 0xFF
    sb         $t0, 0x0($t3)
    addi       $t3, $t3, 0x1
  .L80097274:
    lui        $at, %hi(D_8017BFF4)
    sw         $t3, %lo(D_8017BFF4)($at)
    ld         $t3, 0x70($k0)
    lui        $t2, %hi(D_8017BFF0)
    lw         $t2, %lo(D_8017BFF0)($t2)
    bne        $zero, $t2, .L800973EC
    nop
    addiu      $t2, $zero, 0x78
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L800972A0:
    srl        $t1, $t0, 24
    andi       $t1, $t1, 0x3
    beq        $zero, $t1, .L800973EC
    nop
    lui        $t2, %hi(D_800BAC54)
    lw         $t2, %lo(D_800BAC54)($t2)
    subu       $t2, $t2, $t1
    lui        $at, %hi(D_800BAC54)
    sw         $t2, %lo(D_800BAC54)($at)
    sd         $t3, 0x70($k0)
    lui        $t3, %hi(__osRdb_DbgRead_Buf)
    lw         $t3, %lo(__osRdb_DbgRead_Buf)($t3)
    bne        $zero, $t3, .L800972E0
    nop
    b          .L800973EC
    ld        $t3, 0x70($k0)
  .L800972E0:
    srl        $t2, $t0, 16
    andi       $t2, $t2, 0xFF
    sb         $t2, 0x0($t3)
    addi       $t3, $t3, 0x1
    addi       $t1, $t1, -0x1
    beq        $zero, $t1, .L80097324
    nop
    srl        $t2, $t0, 8
    andi       $t2, $t2, 0xFF
    sb         $t2, 0x0($t3)
    addi       $t3, $t3, 0x1
    addi       $t1, $t1, -0x1
    beq        $zero, $t1, .L80097324
    nop
    andi       $t0, $t0, 0xFF
    sb         $t0, 0x0($t3)
    addi       $t3, $t3, 0x1
  .L80097324:
    lui        $at, %hi(__osRdb_DbgRead_Buf)
    sw         $t3, %lo(__osRdb_DbgRead_Buf)($at)
    ld         $t3, 0x70($k0)
    lui        $t2, %hi(D_800BAC54)
    lw         $t2, %lo(D_800BAC54)($t2)
    bne        $zero, $t2, .L800973EC
    nop
    addiu      $t2, $zero, 0xA0
    lui        $at, %hi(D_800BAC58)
    b          .L80097418
    sw        $t2, %lo(D_800BAC58)($at)
  .L80097350:
    andi       $t2, $t1, 0x2000
    beqz       $t2, .L80097418
    nop
    lui        $t1, (0xC000000C >> 16)
    ori        $t1, $t1, (0xC000000C & 0xFFFF)
    sw         $zero, 0x0($t1)
    lui        $t2, %hi(D_8017BFB0)
    lw         $t2, %lo(D_8017BFB0)($t2)
    bnez       $t2, .L80097388
    nop
    addiu      $t2, $zero, 0x1
    lui        $at, %hi(D_800BACC0)
    b          .L800973EC
    sw        $t2, %lo(D_800BACC0)($at)
  .L80097388:
    addi       $t2, $t2, -0x1
    lui        $at, %hi(D_8017BFB0)
    sw         $t2, %lo(D_8017BFB0)($at)
    lui        $t0, %hi(D_8017BFBC)
    lw         $t0, %lo(D_8017BFBC)($t0)
    lui        $t1, %hi(__osRdb_IP6_CurSend)
    lw         $t1, %lo(__osRdb_IP6_CurSend)($t1)
    sll        $t2, $t1, 2
    add        $t0, $t2, $t0
    lw         $t2, 0x0($t0)
    addi       $t1, $t1, 0x1
    lui        $t0, %hi(D_8017BFC0)
    lw         $t0, %lo(D_8017BFC0)($t0)
    sub        $t0, $t0, $t1
    bgtz       $t0, .L800973CC
    nop
    addiu      $t1, $zero, 0x0
  .L800973CC:
    lui        $at, %hi(__osRdb_IP6_CurSend)
    sw         $t1, %lo(__osRdb_IP6_CurSend)($at)
  .L800973D4:
    mfc0       $t0, $13
    andi       $t0, $t0, 0x2000
    bne        $zero, $t0, .L800973D4
    nop
    lui        $t0, (0xC0000000 >> 16)
    sw         $t2, (0xC0000000 & 0xFFFF)($t0)
  .L800973EC:
    ld         $t0, 0x58($k0)
    ld         $t1, 0x60($k0)
    ld         $t2, 0x68($k0)
    ld         $at, 0x20($k0)
    lw         $k1, 0x118($k0)
    mtc0       $k1, $12
    nop
    nop
    nop
    nop
    eret
  .L80097418:
    addu       $t0, $k0, $zero
    lui        $k0, %hi(D_800BACA0)
    lw         $k0, %lo(D_800BACA0)($k0)
    ld         $t1, 0x20($t0)
    sd         $t1, 0x20($k0)
    ld         $t1, 0x118($t0)
    sd         $t1, 0x118($k0)
    ld         $t1, 0x58($t0)
    sd         $t1, 0x58($k0)
    ld         $t1, 0x60($t0)
    sd         $t1, 0x60($k0)
    ld         $t1, 0x68($t0)
    sd         $t1, 0x68($k0)
    sd         $v0, 0x28($k0)
    sd         $v1, 0x30($k0)
    sd         $a0, 0x38($k0)
    sd         $a1, 0x40($k0)
    sd         $a2, 0x48($k0)
    sd         $a3, 0x50($k0)
    sd         $t3, 0x70($k0)
    sd         $t4, 0x78($k0)
    sd         $t5, 0x80($k0)
    sd         $t6, 0x88($k0)
    sd         $t7, 0x90($k0)
    sd         $s0, 0x98($k0)
    sd         $s1, 0xA0($k0)
    sd         $s2, 0xA8($k0)
    sd         $s3, 0xB0($k0)
    sd         $s4, 0xB8($k0)
    sd         $s5, 0xC0($k0)
    sd         $s6, 0xC8($k0)
    sd         $s7, 0xD0($k0)
    sd         $t8, 0xD8($k0)
    sd         $t9, 0xE0($k0)
    sd         $gp, 0xE8($k0)
    sd         $sp, 0xF0($k0)
    sd         $fp, 0xF8($k0)
    sd         $ra, 0x100($k0)
    mflo       $t0
    sd         $t0, 0x108($k0)
    mfhi       $t0
    sd         $t0, 0x110($k0)
    lw         $k1, 0x118($k0)
    andi       $t1, $k1, 0xFF00
    beqz       $t1, .L80097518
    nop
    lui        $t0, %hi(D_800BAC70)
    addiu      $t0, $t0, %lo(D_800BAC70)
    lw         $t0, 0x0($t0)
    addiu      $at, $zero, -0x1
    xor        $t2, $t0, $at
    andi       $t2, $t2, 0xFF00
    or         $t4, $t1, $t2
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $t3, $k1, $at
    or         $t3, $t3, $t4
    sw         $t3, 0x118($k0)
    andi       $t0, $t0, 0xFF00
    and        $t1, $t1, $t0
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $k1, $k1, $at
    or         $k1, $k1, $t1
  .L80097518:
    lui        $t1, %hi(MI_INTR_MASK_REG)
    lw         $t1, %lo(MI_INTR_MASK_REG)($t1)
    beqz       $t1, .L80097550
    nop
    lui        $t0, %hi(D_800BAC70)
    addiu      $t0, $t0, %lo(D_800BAC70)
    lw         $t0, 0x0($t0)
    srl        $t0, $t0, 16
    addiu      $at, $zero, -0x1
    xor        $t0, $t0, $at
    andi       $t0, $t0, 0x3F
    lw         $t4, 0x128($k0)
    and        $t0, $t0, $t4
    or         $t1, $t1, $t0
  .L80097550:
    sw         $t1, 0x128($k0)
    mfc0       $t0, $14
    sw         $t0, 0x11C($k0)
    lw         $t0, 0x18($k0)
    beqz       $t0, .L800975B4
    nop
    cfc1       $t0, $31
    nop
    sw         $t0, 0x12C($k0)
    sdc1       $fv0, 0x130($k0)
    sdc1       $fv1, 0x138($k0)
    sdc1       $ft0, 0x140($k0)
    sdc1       $ft1, 0x148($k0)
    sdc1       $ft2, 0x150($k0)
    sdc1       $ft3, 0x158($k0)
    sdc1       $fa0, 0x160($k0)
    sdc1       $fa1, 0x168($k0)
    sdc1       $ft4, 0x170($k0)
    sdc1       $ft5, 0x178($k0)
    sdc1       $fs0, 0x180($k0)
    sdc1       $fs1, 0x188($k0)
    sdc1       $fs2, 0x190($k0)
    sdc1       $fs3, 0x198($k0)
    sdc1       $fs4, 0x1A0($k0)
    sdc1       $fs5, 0x1A8($k0)
  .L800975B4:
    mfc0       $t0, $13
    sw         $t0, 0x120($k0)
    addiu      $t1, $zero, 0x2
    sh         $t1, 0x10($k0)
    lui        $a0, %hi(D_800BAC5C)
    lw         $a0, %lo(D_800BAC5C)($a0)
    beqz       $a0, .L800975E8
    nop
    lui        $at, %hi(D_800BAC5C)
    jal        kdebugserver
    sw        $zero, %lo(D_800BAC5C)($at)
    b          .L80097BFC
    nop
  .L800975E8:
    lui        $a0, %hi(D_800BAC58)
    lw         $a0, %lo(D_800BAC58)($a0)
    beqz       $a0, .L80097608
    nop
    lui        $at, %hi(D_800BAC58)
    jal        send_mesg
    sw        $zero, %lo(D_800BAC58)($at)
    lw         $t0, 0x120($k0)
  .L80097608:
    andi       $t1, $t0, 0x7C
    addiu      $t2, $zero, 0x24
    beq        $t1, $t2, .L800978F8
    nop
    addiu      $t2, $zero, 0x2C
    beq        $t1, $t2, handle_CpU
    nop
    addiu      $t2, $zero, 0x0
    bne        $t1, $t2, .L8009795C
    nop
    and        $s0, $k1, $t0
  .L80097634:
    andi       $t1, $s0, 0xFF00
    srl        $t2, $t1, 12
    bnez       $t2, .L8009764C
    nop
    srl        $t2, $t1, 8
    addi       $t2, $t2, 0x10
  .L8009764C:
    lui        $at, %hi(D_80007D80)
    addu       $at, $at, $t2
    lbu        $t2, %lo(D_80007D80)($at)
    lui        $at, %hi(jtbl_80007DA0)
    addu       $at, $at, $t2
    lw         $t2, %lo(jtbl_80007DA0)($at)
    jr         $t2
    nop
  jlabel .L8009766C
    addiu      $at, $zero, -0x2001
    b          .L80097634
    and       $s0, $s0, $at
  jlabel .L80097678
    addiu      $at, $zero, -0x4001
    b          .L80097634
    and       $s0, $s0, $at
  jlabel .L80097684
    mfc0       $t1, $11
    mtc0       $t1, $11
    addiu      $a0, $zero, 0x18
    jal        send_mesg
    nop
    lui        $at, (0xFFFF7FFF >> 16)
    ori        $at, $at, (0xFFFF7FFF & 0xFFFF)
    b          .L80097634
    and       $s0, $s0, $at
  jlabel .L800976A8
    addiu      $a0, $zero, 0x10
    addiu      $at, $zero, -0x801
    and        $s0, $s0, $at
    lui        $sp, %hi(leoDiskStack)
    addiu      $sp, $sp, %lo(leoDiskStack)
    addiu      $sp, $sp, 0xFF0
    addiu      $t2, $zero, 0x4
    lui        $at, %hi(D_800BAC40)
    addu       $at, $at, $t2
    lw         $t2, %lo(D_800BAC40)($at)
    beqz       $t2, .L800976F0
    nop
    jalr       $t2
    nop
    beqz       $v0, .L800976F0
    addiu     $a0, $zero, 0x10
    b          .L80097910
    nop
  .L800976F0:
    jal        send_mesg
    nop
    b          .L80097634
    nop
  jlabel .L80097700
    lui        $s1, %hi(MI_INTR_REG)
    lw         $s1, %lo(MI_INTR_REG)($s1)
    lui        $t0, %hi(D_800BAC70)
    addiu      $t0, $t0, %lo(D_800BAC70)
    lw         $t0, 0x0($t0)
    srl        $t0, $t0, 16
    and        $s1, $s1, $t0
    andi       $t1, $s1, 0x1
    beqz       $t1, .L80097774
    nop
    andi       $s1, $s1, 0x3E
    lui        $t4, %hi(SP_STATUS_REG)
    lw         $t4, %lo(SP_STATUS_REG)($t4)
    ori        $t1, $zero, 0x8008
    lui        $at, %hi(SP_STATUS_REG)
    sw         $t1, %lo(SP_STATUS_REG)($at)
    andi       $t4, $t4, 0x300
    beqz       $t4, .L80097764
    nop
    jal        send_mesg
    addiu     $a0, $zero, 0x20
    beqz       $s1, .L80097840
    nop
    b          .L80097774
    nop
  .L80097764:
    jal        send_mesg
    addiu     $a0, $zero, 0x58
    beqz       $s1, .L80097840
    nop
  .L80097774:
    andi       $t1, $s1, 0x8
    beqz       $t1, .L8009779C
    nop
    andi       $s1, $s1, 0x37
    lui        $at, %hi(VI_CURRENT_REG)
    sw         $zero, %lo(VI_CURRENT_REG)($at)
    jal        send_mesg
    addiu     $a0, $zero, 0x38
    beqz       $s1, .L80097840
    nop
  .L8009779C:
    andi       $t1, $s1, 0x4
    beqz       $t1, .L800977C8
    nop
    andi       $s1, $s1, 0x3B
    addiu      $t1, $zero, 0x1
    lui        $at, %hi(AI_STATUS_REG)
    sw         $t1, %lo(AI_STATUS_REG)($at)
    jal        send_mesg
    addiu     $a0, $zero, 0x30
    beqz       $s1, .L80097840
    nop
  .L800977C8:
    andi       $t1, $s1, 0x2
    beqz       $t1, .L800977F0
    nop
    andi       $s1, $s1, 0x3D
    lui        $at, %hi(SI_STATUS_REG)
    sw         $zero, %lo(SI_STATUS_REG)($at)
    jal        send_mesg
    addiu     $a0, $zero, 0x28
    beqz       $s1, .L80097840
    nop
  .L800977F0:
    andi       $t1, $s1, 0x10
    beqz       $t1, .L8009781C
    nop
    andi       $s1, $s1, 0x2F
    addiu      $t1, $zero, 0x2
    lui        $at, %hi(PI_STATUS_REG)
    sw         $t1, %lo(PI_STATUS_REG)($at)
    jal        send_mesg
    addiu     $a0, $zero, 0x40
    beqz       $s1, .L80097840
    nop
  .L8009781C:
    andi       $t1, $s1, 0x20
    beqz       $t1, .L80097840
    nop
    andi       $s1, $s1, 0x1F
    addiu      $t1, $zero, 0x800
    lui        $at, %hi(MI_MODE_REG)
    sw         $t1, %lo(MI_MODE_REG)($at)
    jal        send_mesg
    addiu     $a0, $zero, 0x48
  .L80097840:
    addiu      $at, $zero, -0x401
    b          .L80097634
    and       $s0, $s0, $at
  jlabel .L8009784C
    lw         $k1, 0x118($k0)
    addiu      $at, $zero, -0x1001
    and        $k1, $k1, $at
    sw         $k1, 0x118($k0)
    lui        $t1, %hi(D_800BAC6C)
    addiu      $t1, $t1, %lo(D_800BAC6C)
    lw         $t2, 0x0($t1)
    beqz       $t2, .L8009787C
    nop
    addiu      $at, $zero, -0x1001
    b          .L80097910
    and       $s0, $s0, $at
  .L8009787C:
    addiu      $t2, $zero, 0x1
    sw         $t2, 0x0($t1)
    jal        send_mesg
    addiu     $a0, $zero, 0x70
    addiu      $at, $zero, -0x1001
    and        $s0, $s0, $at
    lui        $t2, %hi(D_800BAC98)
    lw         $t2, %lo(D_800BAC98)($t2)
    lw         $k1, 0x118($t2)
    addiu      $at, $zero, -0x1001
    and        $k1, $k1, $at
    b          .L80097910
    sw        $k1, 0x118($t2)
  jlabel .L800978B0
    addiu      $at, $zero, -0x201
    and        $t0, $t0, $at
    mtc0       $t0, $13
    addiu      $a0, $zero, 0x8
    jal        send_mesg
    nop
    addiu      $at, $zero, -0x201
    b          .L80097634
    and       $s0, $s0, $at
  jlabel .L800978D4
    addiu      $at, $zero, -0x101
    and        $t0, $t0, $at
    mtc0       $t0, $13
    addiu      $a0, $zero, 0x0
    jal        send_mesg
    nop
    addiu      $at, $zero, -0x101
    b          .L80097634
    and       $s0, $s0, $at
  .L800978F8:
    addiu      $t1, $zero, 0x1
    sh         $t1, 0x12($k0)
    jal        send_mesg
    addiu     $a0, $zero, 0x50
    b          .L80097910
    nop
  jlabel .L80097910
    lw         $t1, 0x4($k0)
    lui        $t2, %hi(D_800BAC98)
    lw         $t2, %lo(D_800BAC98)($t2)
    lw         $t3, 0x4($t2)
    slt        $at, $t1, $t3
    beqz       $at, .L80097944
    nop
    addu       $a1, $k0, $zero
    lui        $a0, %hi(D_800BAC98)
    jal        __osEnqueueThread
    addiu     $a0, $a0, %lo(D_800BAC98)
    j          __osDispatchThread
    nop
  .L80097944:
    lui        $t1, %hi(D_800BAC98)
    addiu      $t1, $t1, %lo(D_800BAC98)
    lw         $t2, 0x0($t1)
    sw         $t2, 0x0($k0)
    j          __osDispatchThread
    sw        $k0, 0x0($t1)
  .L8009795C:
    lui        $at, %hi(D_800BACA4)
    sw         $k0, %lo(D_800BACA4)($at)
    addiu      $t1, $zero, 0x1
    sh         $t1, 0x10($k0)
    addiu      $t1, $zero, 0x2
    sh         $t1, 0x12($k0)
    mfc0       $t2, $8
    sw         $t2, 0x124($k0)
    jal        send_mesg
    addiu     $a0, $zero, 0x60
    j          __osDispatchThread
    nop
endlabel __osException

nonmatching send_mesg, 0xBC

glabel send_mesg
    addu       $s2, $ra, $zero
    lui        $t2, %hi(__osEventStateTab)
    addiu      $t2, $t2, %lo(__osEventStateTab)
    addu       $t2, $t2, $a0
    lw         $t1, 0x0($t2)
    beqz       $t1, .L80097A40
    nop
    lw         $t3, 0x8($t1)
    lw         $t4, 0x10($t1)
    slt        $at, $t3, $t4
    beqz       $at, .L80097A40
    nop
    lw         $t5, 0xC($t1)
    addu       $t5, $t5, $t3
    div        $zero, $t5, $t4
    bnez       $t4, .L800979D4
    nop
    break      7
  .L800979D4:
    addiu      $at, $zero, -0x1
    bne        $t4, $at, .L800979EC
    lui       $at, (0x80000000 >> 16)
    bne        $t5, $at, .L800979EC
    nop
    break      6
  .L800979EC:
    mfhi       $t5
    lw         $t4, 0x14($t1)
    addiu      $at, $zero, 0x4
    mult       $t5, $at
    mflo       $t5
    addu       $t4, $t4, $t5
    lw         $t5, 0x4($t2)
    sw         $t5, 0x0($t4)
    addiu      $t2, $t3, 0x1
    sw         $t2, 0x8($t1)
    lw         $t2, 0x0($t1)
    lw         $t3, 0x0($t2)
    beqz       $t3, .L80097A40
    nop
    jal        __osPopThread
    addu      $a0, $t1, $zero
    addu       $t2, $v0, $zero
    addu       $a1, $t2, $zero
    lui        $a0, %hi(D_800BAC98)
    jal        __osEnqueueThread
    addiu     $a0, $a0, %lo(D_800BAC98)
  .L80097A40:
    jr         $s2
    nop
endlabel send_mesg

/* Handwritten function */
nonmatching handle_CpU, 0x34

glabel handle_CpU
    lui        $at, (0x30000000 >> 16)
    and        $t1, $t0, $at
    srl        $t1, $t1, 28
    addiu      $t2, $zero, 0x1
    bne        $t1, $t2, .L8009795C
    nop
    addiu      $t1, $zero, 0x1
    sw         $t1, 0x18($k0)
    lw         $k1, 0x118($k0)
    lui        $at, (0x20000000 >> 16)
    or         $k1, $k1, $at
    b          .L80097944
    sw        $k1, 0x118($k0)
endlabel handle_CpU

/* Handwritten function */
nonmatching __osEnqueueAndYield, 0x108

glabel __osEnqueueAndYield
    lui        $a1, %hi(D_800BACA0)
    lw         $a1, %lo(D_800BACA0)($a1)
    mfc0       $t0, $12
    ori        $t0, $t0, 0x2
    sw         $t0, 0x118($a1)
    sd         $s0, 0x98($a1)
    sd         $s1, 0xA0($a1)
    sd         $s2, 0xA8($a1)
    sd         $s3, 0xB0($a1)
    sd         $s4, 0xB8($a1)
    sd         $s5, 0xC0($a1)
    sd         $s6, 0xC8($a1)
    sd         $s7, 0xD0($a1)
    sd         $gp, 0xE8($a1)
    sd         $sp, 0xF0($a1)
    sd         $fp, 0xF8($a1)
    sd         $ra, 0x100($a1)
    sw         $ra, 0x11C($a1)
    lw         $k1, 0x18($a1)
    beqz       $k1, .L80097AF4
    nop
    cfc1       $k1, $31
    nop
    sw         $k1, 0x12C($a1)
    sdc1       $fs0, 0x180($a1)
    sdc1       $fs1, 0x188($a1)
    sdc1       $fs2, 0x190($a1)
    sdc1       $fs3, 0x198($a1)
    sdc1       $fs4, 0x1A0($a1)
    sdc1       $fs5, 0x1A8($a1)
  .L80097AF4:
    lw         $k1, 0x118($a1)
    andi       $t1, $k1, 0xFF00
    beqz       $t1, .L80097B34
    nop
    lui        $t0, %hi(D_800BAC70)
    addiu      $t0, $t0, %lo(D_800BAC70)
    lw         $t0, 0x0($t0)
    addiu      $at, $zero, -0x1
    xor        $t0, $t0, $at
    andi       $t0, $t0, 0xFF00
    or         $t1, $t1, $t0
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $k1, $k1, $at
    or         $k1, $k1, $t1
    sw         $k1, 0x118($a1)
  .L80097B34:
    lui        $k1, %hi(MI_INTR_MASK_REG)
    lw         $k1, %lo(MI_INTR_MASK_REG)($k1)
    beqz       $k1, .L80097B6C
    nop
    lui        $k0, %hi(D_800BAC70)
    addiu      $k0, $k0, %lo(D_800BAC70)
    lw         $k0, 0x0($k0)
    srl        $k0, $k0, 16
    addiu      $at, $zero, -0x1
    xor        $k0, $k0, $at
    andi       $k0, $k0, 0x3F
    lw         $t0, 0x128($a1)
    and        $k0, $k0, $t0
    or         $k1, $k1, $k0
  .L80097B6C:
    beqz       $a0, .L80097B7C
    sw        $k1, 0x128($a1)
    jal        __osEnqueueThread
    nop
  .L80097B7C:
    j          __osDispatchThread
    nop
endlabel __osEnqueueAndYield

nonmatching __osEnqueueThread, 0x48

glabel __osEnqueueThread
    addu       $t9, $a0, $zero
    lw         $t8, 0x0($a0)
    lw         $t7, 0x4($a1)
    lw         $t6, 0x4($t8)
    slt        $at, $t6, $t7
    bnez       $at, .L80097BB8
    nop
  .L80097BA0:
    addu       $t9, $t8, $zero
    lw         $t8, 0x0($t8)
    lw         $t6, 0x4($t8)
    slt        $at, $t6, $t7
    beqz       $at, .L80097BA0
    nop
  .L80097BB8:
    lw         $t8, 0x0($t9)
    sw         $t8, 0x0($a1)
    sw         $a1, 0x0($t9)
    jr         $ra
    sw        $a0, 0x8($a1)
endlabel __osEnqueueThread

nonmatching __osPopThread, 0x10

glabel __osPopThread
    lw         $v0, 0x0($a0)
    lw         $t9, 0x0($v0)
    jr         $ra
    sw        $t9, 0x0($a0)
endlabel __osPopThread

/* Handwritten function */
nonmatching __osDispatchThread, 0x17C

glabel __osDispatchThread
    lui        $a0, %hi(D_800BAC98)
    jal        __osPopThread
    addiu     $a0, $a0, %lo(D_800BAC98)
    lui        $at, %hi(D_800BACA0)
    sw         $v0, %lo(D_800BACA0)($at)
    addiu      $t0, $zero, 0x4
    sh         $t0, 0x10($v0)
    addu       $k0, $v0, $zero
  .L80097BFC:
    lw         $k1, 0x118($k0)
    lui        $t0, %hi(D_800BAC70)
    addiu      $t0, $t0, %lo(D_800BAC70)
    lw         $t0, 0x0($t0)
    andi       $t0, $t0, 0xFF00
    andi       $t1, $k1, 0xFF00
    and        $t1, $t1, $t0
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $k1, $k1, $at
    or         $k1, $k1, $t1
    mtc0       $k1, $12
    ld         $at, 0x20($k0)
    ld         $v0, 0x28($k0)
    ld         $v1, 0x30($k0)
    ld         $a0, 0x38($k0)
    ld         $a1, 0x40($k0)
    ld         $a2, 0x48($k0)
    ld         $a3, 0x50($k0)
    ld         $t0, 0x58($k0)
    ld         $t1, 0x60($k0)
    ld         $t2, 0x68($k0)
    ld         $t3, 0x70($k0)
    ld         $t4, 0x78($k0)
    ld         $t5, 0x80($k0)
    ld         $t6, 0x88($k0)
    ld         $t7, 0x90($k0)
    ld         $s0, 0x98($k0)
    ld         $s1, 0xA0($k0)
    ld         $s2, 0xA8($k0)
    ld         $s3, 0xB0($k0)
    ld         $s4, 0xB8($k0)
    ld         $s5, 0xC0($k0)
    ld         $s6, 0xC8($k0)
    ld         $s7, 0xD0($k0)
    ld         $t8, 0xD8($k0)
    ld         $t9, 0xE0($k0)
    ld         $gp, 0xE8($k0)
    ld         $sp, 0xF0($k0)
    ld         $fp, 0xF8($k0)
    ld         $ra, 0x100($k0)
    ld         $k1, 0x108($k0)
    mtlo       $k1
    ld         $k1, 0x110($k0)
    mthi       $k1
    lw         $k1, 0x11C($k0)
    mtc0       $k1, $14
    lw         $k1, 0x18($k0)
    beqz       $k1, .L80097D0C
    nop
    lw         $k1, 0x12C($k0)
    ctc1       $k1, $31
    ldc1       $fv0, 0x130($k0)
    ldc1       $fv1, 0x138($k0)
    ldc1       $ft0, 0x140($k0)
    ldc1       $ft1, 0x148($k0)
    ldc1       $ft2, 0x150($k0)
    ldc1       $ft3, 0x158($k0)
    ldc1       $fa0, 0x160($k0)
    ldc1       $fa1, 0x168($k0)
    ldc1       $ft4, 0x170($k0)
    ldc1       $ft5, 0x178($k0)
    ldc1       $fs0, 0x180($k0)
    ldc1       $fs1, 0x188($k0)
    ldc1       $fs2, 0x190($k0)
    ldc1       $fs3, 0x198($k0)
    ldc1       $fs4, 0x1A0($k0)
    ldc1       $fs5, 0x1A8($k0)
  .L80097D0C:
    lw         $k1, 0x128($k0)
    lui        $k0, %hi(D_800BAC70)
    addiu      $k0, $k0, %lo(D_800BAC70)
    lw         $k0, 0x0($k0)
    srl        $k0, $k0, 16
    and        $k1, $k1, $k0
    sll        $k1, $k1, 1
    lui        $k0, %hi(D_80007D00)
    addiu      $k0, $k0, %lo(D_80007D00)
    addu       $k1, $k1, $k0
    lhu        $k1, 0x0($k1)
    lui        $k0, %hi(MI_INTR_MASK_REG)
    ori        $k0, $k0, %lo(MI_INTR_MASK_REG)
    sw         $k1, 0x0($k0)
    nop
    nop
    nop
    nop
    eret
endlabel __osDispatchThread

nonmatching __osCleanupThread, 0xC

glabel __osCleanupThread
    addu       $a0, $zero, $zero
    jal        osDestroyThread
    nop
endlabel __osCleanupThread
    nop
    nop
    nop

.section .rodata, "a"

nonmatching D_80007D00

dlabel D_80007D00
    .short 0x0555
    .short 0x0556
    .short 0x0559
    .short 0x055A
    .short 0x0565
    .short 0x0566
    .short 0x0569
    .short 0x056A
    .short 0x0595
    .short 0x0596
    .short 0x0599
    .short 0x059A
    .short 0x05A5
    .short 0x05A6
    .short 0x05A9
    .short 0x05AA
    .short 0x0655
    .short 0x0656
    .short 0x0659
    .short 0x065A
    .short 0x0665
    .short 0x0666
    .short 0x0669
    .short 0x066A
    .short 0x0695
    .short 0x0696
    .short 0x0699
    .short 0x069A
    .short 0x06A5
    .short 0x06A6
    .short 0x06A9
    .short 0x06AA
    .short 0x0955
    .short 0x0956
    .short 0x0959
    .short 0x095A
    .short 0x0965
    .short 0x0966
    .short 0x0969
    .short 0x096A
    .short 0x0995
    .short 0x0996
    .short 0x0999
    .short 0x099A
    .short 0x09A5
    .short 0x09A6
    .short 0x09A9
    .short 0x09AA
    .short 0x0A55
    .short 0x0A56
    .short 0x0A59
    .short 0x0A5A
    .short 0x0A65
    .short 0x0A66
    .short 0x0A69
    .short 0x0A6A
    .short 0x0A95
    .short 0x0A96
    .short 0x0A99
    .short 0x0A9A
    .short 0x0AA5
    .short 0x0AA6
    .short 0x0AA9
    .short 0x0AAA
enddlabel D_80007D00

nonmatching D_80007D80

dlabel D_80007D80
    .byte 0x00
    .byte 0x14
    .byte 0x18
    .byte 0x18
    .byte 0x1C
    .byte 0x1C
    .byte 0x1C
    .byte 0x1C
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x00
    .byte 0x04
    .byte 0x08
    .byte 0x08
    .byte 0x0C
    .byte 0x0C
    .byte 0x0C
    .byte 0x0C
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
enddlabel D_80007D80

.align 3
nonmatching jtbl_80007DA0

dlabel jtbl_80007DA0
    .word .L80097910
    .word .L800978D4
    .word .L800978B0
    .word .L80097700
    .word .L800976A8
    .word .L8009784C
    .word .L8009766C
    .word .L80097678
    .word .L80097684
enddlabel jtbl_80007DA0

nonmatching D_80007DC4

dlabel D_80007DC4
    .word 0x00000000
    .word 0x00000000
    .word 0x00010000
    .word 0x00000000
    .word 0x01010101
    .word 0x01010101
    .word 0x01010101
    .word 0x01010100
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
enddlabel D_80007DC4

.section .data, "wa"

nonmatching D_800BAC40

dlabel D_800BAC40
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
enddlabel D_800BAC40

nonmatching D_800BAC54

dlabel D_800BAC54
    .word 0x00000000
enddlabel D_800BAC54

nonmatching D_800BAC58

dlabel D_800BAC58
    .word 0x00000000
enddlabel D_800BAC58

nonmatching D_800BAC5C

dlabel D_800BAC5C
    .word 0x00000000
enddlabel D_800BAC5C
