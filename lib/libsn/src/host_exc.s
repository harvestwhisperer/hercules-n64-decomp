# SN libsn debug-monitor exception layer (hand-written): hooks the CPU exception vectors, saves
# and restores the full CPU context around host_monitor_service, and answers the monitor's
# service calls (`break 1` to `break 1, 8`: break codes 0x400-0x408). The context is host_context
# (host_io .bss, a HostContext from include/types/libsn.h): GPR n at n*8, the k0 saved in ErrorEPC
# at 0xD0, lo/hi at 0x100/0x108, the resume PC at 0x110, COP0 register n at 0x118 + n*8, FPRs
# from 0x218, FCR0/FCR31 at 0x318/0x31C, the stop reason (`running`) at 0x320, `armed` at 0x322,
# the saved $at/$v0 at 0x328/0x330, the exception-code mask at 0x338 and the in-monitor flag at
# 0x33C.

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.set UT_VEC, 0x80000000  # TLB refill exception vector (R4300.h)

.section .text, "ax"

# Vector stubs. The 5 words at +0x00 replace the general exception vector (0x80000180) and the
# 5 at +0x38 the TLB refill vector (0x80000000): each saves $k0 in ErrorEPC and jumps to the
# exception handler. The vectors' own first 5 words are saved in the nops at +0x14 and +0x4C,
# which then continue the original handlers at 0x80000194 and 0x80000014.
nonmatching host_vector_stubs, 0x70

glabel host_vector_stubs
    mtc0       $k0, $30
    lui        $k0, %hi(host_exc_handler)
    addiu      $k0, $k0, %lo(host_exc_handler)
    jr         $k0
    nop
  .L80008FE4:
    nop
    nop
    nop
    nop
    nop
    lui        $k0, (0x80000194 >> 16)
    ori        $k0, $k0, (0x80000194 & 0xFFFF)
    jr         $k0
    nop
    mtc0       $k0, $30
    lui        $k0, %hi(host_exc_handler)
    addiu      $k0, $k0, %lo(host_exc_handler)
    jr         $k0
    nop
  alabel D_8000901C
    nop
    nop
    nop
    nop
    nop
    lui        $k0, (0x80000014 >> 16)
    ori        $k0, $k0, (0x80000014 & 0xFFFF)
    jr         $k0
    nop
endlabel host_vector_stubs

# Installs the vector stubs (saving the original vector words), flushes both caches and sets the
# exception-code mask to every code except Int (0) and CpU (11).
nonmatching host_install_vectors, 0xAC

glabel host_install_vectors
    addi       $sp, $sp, -0x8
    sw         $ra, 0x0($sp)
    lui        $t0, %hi(host_vector_stubs)
    addiu      $t0, $t0, %lo(host_vector_stubs)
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
    lui        $t0, %hi(host_vector_stubs + 0x38)
    addiu      $t0, $t0, %lo(host_vector_stubs + 0x38)
    lui        $t1, %hi(D_8000901C)
    addiu      $t1, $t1, %lo(D_8000901C)
    lui        $t2, %hi(UT_VEC)
    lui        $t3, %hi(D_8000901C)
    addiu      $t3, $t3, %lo(D_8000901C)
  .L800090A4:
    lw         $t4, %lo(UT_VEC)($t2)
    lw         $t5, 0x0($t0)
    addiu      $t0, $t0, 0x4
    sw         $t4, 0x0($t1)
    addiu      $t1, $t1, 0x4
    sw         $t5, %lo(UT_VEC)($t2)
    bne        $t0, $t3, .L800090A4
    addiu     $t2, $t2, 0x4
    jal        host_dcache_flush
    nop
    jal        host_icache_invalidate
    nop
    addiu      $t0, $zero, -0x802
    lui        $at, %hi(host_exc_mask)
    sw         $t0, %lo(host_exc_mask)($at)
    lw         $ra, 0x0($sp)
    jr         $ra
    addi      $sp, $sp, 0x8
endlabel host_install_vectors

# Writes back and invalidates the whole 8 KB data cache (Index_Writeback_Invalidate_D).
nonmatching host_dcache_flush, 0x1C

glabel host_dcache_flush
    lui        $t0, 0x8000
    addiu      $t1, $t0, (0x80001FF0 & 0xFFFF)
  .L800090F4:
    cache      0x01, 0x0($t0)
    bne        $t0, $t1, .L800090F4
    addiu     $t0, $t0, 0x10
    jr         $ra
    nop
endlabel host_dcache_flush

# Invalidates the whole 16 KB instruction cache (Index_Invalidate_I).
nonmatching host_icache_invalidate, 0x1C

glabel host_icache_invalidate
    lui        $t0, 0x8000
    addiu      $t1, $t0, (0x80003FE0 & 0xFFFF)
  .L80009110:
    cache      0x00, 0x0($t0)
    bne        $t0, $t1, .L80009110
    addiu     $t0, $t0, 0x20
    jr         $ra
    nop
endlabel host_icache_invalidate

# Returns the COP0 Status register.
nonmatching host_get_sr, 0xC

glabel host_get_sr
    mfc0       $v0, $12
    jr         $ra
    nop
endlabel host_get_sr

# Sets the COP0 Status register.
nonmatching host_set_sr, 0xC

glabel host_set_sr
    mtc0       $a0, $12
    jr         $ra
    nop
endlabel host_set_sr

# Exception handler (entered from the vector stubs with $k0 in ErrorEPC). An exception whose
# code is clear in the mask goes to the original handler; so does an interrupt without the cart
# interrupt (Cause IP3) pending. A `break` with code 0x400-0x408 is a service call (jump table;
# the range check also lets 0x409 through, which reads past the table). Any other masked
# exception, a cart interrupt or a stop request saves the context, switches to the monitor
# stack (below D_800BC950), runs host_monitor_service, flushes the caches and restores the
# context. Service calls: 0x400 enters the monitor if the host has a request
# pending (HOST_REQ != 0) and it isn't already running; 0x401/0x402 stop with reason -1;
# 0x403/0x404 stop as a plain break; 0x405 restores the original vectors; 0x406 sets the
# exception-code mask from $a0; 0x407 stops with reason 0 after the break; 0x408 returns
# host_iface_init's address in $v0. The service calls that return resume after the break.
nonmatching host_exc_handler, 0x34C

glabel host_exc_handler
    lui        $k0, %hi(host_context)
    addiu      $k0, $k0, %lo(host_context)
    sd         $at, 0x328($k0)
    sd         $v0, 0x330($k0)
    mfc0       $at, $13
    lw         $v0, 0x338($k0)
    srl        $at, $at, 2
    andi       $at, $at, 0x1F
    beqz       $at, .L80009180
    srlv      $v0, $v0, $at
    andi       $v0, $v0, 0x1
    bnez       $v0, .L8000919C
    nop
  .L80009170:
    ld         $at, 0x328($k0)
    ld         $v0, 0x330($k0)
    bgez       $zero, .L80008FE4
    nop
  .L80009180:
    mfc0       $at, $13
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
    mfc0       $v0, $14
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
    sb         $at, 0x320($k0)
    sb         $zero, 0x322($k0)
  .L800091D4:
    addiu      $at, $zero, 0x1
    sw         $at, 0x33C($k0)
    ld         $at, 0x328($k0)
    ld         $v0, 0x330($k0)
    sd         $ra, 0xF8($k0)
    jal        host_save_context
    nop
    lui        $sp, %hi(D_800BC950)
    addiu      $sp, $sp, %lo(D_800BC950)
    jal        host_monitor_service
    nop
    jal        host_dcache_flush
    nop
    jal        host_icache_invalidate
    nop
    lui        $k0, %hi(host_context)
    addiu      $k0, $k0, %lo(host_context)
    addiu      $at, $zero, 0x1
    sb         $at, 0x320($k0)
    ld         $t0, 0x108($k0)
    nop
    mthi       $t0
    ld         $t0, 0x100($k0)
    nop
    mtlo       $t0
    ld         $t0, 0x178($k0)
    nop
    mtc0       $t0, $12
    ld         $t0, 0x110($k0)
    nop
    mtc0       $t0, $14
    ld         $t0, 0xD0($k0)
    mtc0       $t0, $30
    ld         $t0, 0x178($k0)
    lui        $t1, (0x20000000 >> 16)
    and        $t1, $t1, $t0
    beqz       $t1, .L80009314
    nop
    lw         $t0, 0x318($k0)
    nop
    ctc1       $t0, $0
    lw         $t0, 0x31C($k0)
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
    ld         $at, 0x8($k0)
    ld         $v0, 0x10($k0)
    ld         $v1, 0x18($k0)
    ld         $a0, 0x20($k0)
    ld         $a1, 0x28($k0)
    ld         $a2, 0x30($k0)
    ld         $a3, 0x38($k0)
    ld         $t0, 0x40($k0)
    ld         $t1, 0x48($k0)
    ld         $t2, 0x50($k0)
    ld         $t3, 0x58($k0)
    ld         $t4, 0x60($k0)
    ld         $t5, 0x68($k0)
    ld         $t6, 0x70($k0)
    ld         $t7, 0x78($k0)
    ld         $s0, 0x80($k0)
    ld         $s1, 0x88($k0)
    ld         $s2, 0x90($k0)
    ld         $s3, 0x98($k0)
    ld         $s4, 0xA0($k0)
    ld         $s5, 0xA8($k0)
    ld         $s6, 0xB0($k0)
    ld         $s7, 0xB8($k0)
    ld         $t8, 0xC0($k0)
    ld         $t9, 0xC8($k0)
    ld         $k1, 0xD8($k0)
    ld         $gp, 0xE0($k0)
    ld         $sp, 0xE8($k0)
    ld         $fp, 0xF0($k0)
    ld         $ra, 0xF8($k0)
    sw         $zero, 0x33C($k0)
    mfc0       $k0, $30
    eret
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
    lw         $at, 0x33C($k0)
    nop
    bnez       $at, .L8000952C
    nop
    addiu      $at, $zero, 0x64
  .L80009400:
    bnez       $at, .L80009400
    addi      $at, $at, -0x1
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
    sd         $v1, 0x18($k0)
    sd         $a0, 0x20($k0)
    sd         $ra, 0xF8($k0)
    bal        host_restore_vectors
    nop
    ld         $ra, 0xF8($k0)
    ld         $a0, 0x20($k0)
    bgez       $zero, .L8000952C
    ld        $v1, 0x18($k0)
endlabel host_exc_handler

# Restores the original exception vector words saved by the install, and flushes both caches.
# (The handler's service-call cases follow it in memory.)
nonmatching host_restore_vectors, 0xC4

glabel host_restore_vectors
    lui        $v1, (0x80000180 >> 16)
    ori        $v1, $v1, (0x80000180 & 0xFFFF)
    lui        $v0, %hi(.L80008FE4)
    addiu      $v0, $v0, %lo(.L80008FE4)
    addi       $a0, $v0, 0x14
  .L8000949C:
    lw         $at, 0x0($v0)
    addi       $v0, $v0, 0x4
    sw         $at, 0x0($v1)
    addi       $v1, $v1, 0x4
    bne        $v0, $a0, .L8000949C
    nop
    lui        $v1, %hi(UT_VEC)
    lui        $v0, %hi(D_8000901C)
    addiu      $v0, $v0, %lo(D_8000901C)
    addi       $a0, $v0, 0x14
  .L800094C4:
    lw         $at, 0x0($v0)
    addi       $v0, $v0, 0x4
    sw         $at, %lo(UT_VEC)($v1)
    addi       $v1, $v1, 0x4
    bne        $v0, $a0, .L800094C4
    nop
    jal        host_dcache_flush
    nop
    jal        host_icache_invalidate
    nop
    jr         $ra
    nop
  .L800094F4:
    sw         $a0, 0x338($k0)
    j          .L8000952C
    nop
  .L80009500:
    mfc0       $at, $14
    nop
    addiu      $at, $at, 0x4
    mtc0       $at, $14
    addiu      $at, $zero, 0x0
    j          .L800091CC
    nop
  .L8000951C:
    lui        $v0, %hi(host_iface_init)
    addiu      $v0, $v0, %lo(host_iface_init)
    j          .L8000952C
    nop
  .L8000952C:
    mfc0       $at, $14
    nop
    addiu      $at, $at, 0x4
    mtc0       $at, $14
    ld         $at, 0x328($k0)
    ld         $v0, 0x330($k0)
    mfc0       $k0, $30
    eret
endlabel host_restore_vectors

# Saves the CPU context into host_context ($k0): GPRs, the k0 in ErrorEPC, lo/hi, all COP0
# registers, the FPU registers when Status.CU1 is set (the odd ones too when Status.FR is set),
# and the resume PC (ErrorEPC when Status.ERL is set, else EPC).
nonmatching host_save_context, 0x300

glabel host_save_context
    sd         $zero, 0x0($k0)
    sd         $at, 0x8($k0)
    sd         $v0, 0x10($k0)
    sd         $v1, 0x18($k0)
    sd         $a0, 0x20($k0)
    sd         $a1, 0x28($k0)
    sd         $a2, 0x30($k0)
    sd         $a3, 0x38($k0)
    sd         $t0, 0x40($k0)
    sd         $t1, 0x48($k0)
    sd         $t2, 0x50($k0)
    sd         $t3, 0x58($k0)
    sd         $t4, 0x60($k0)
    sd         $t5, 0x68($k0)
    sd         $t6, 0x70($k0)
    sd         $t7, 0x78($k0)
    sd         $s0, 0x80($k0)
    sd         $s1, 0x88($k0)
    sd         $s2, 0x90($k0)
    sd         $s3, 0x98($k0)
    sd         $s4, 0xA0($k0)
    sd         $s5, 0xA8($k0)
    sd         $s6, 0xB0($k0)
    sd         $s7, 0xB8($k0)
    sd         $t8, 0xC0($k0)
    sd         $t9, 0xC8($k0)
    sd         $k1, 0xD8($k0)
    sd         $gp, 0xE0($k0)
    sd         $sp, 0xE8($k0)
    sd         $fp, 0xF0($k0)
    mfc0       $t0, $30
    sd         $t0, 0xD0($k0)
    mflo       $t0
    sd         $t0, 0x100($k0)
    mfhi       $t0
    sd         $t0, 0x108($k0)
    mfc0       $t0, $0
    nop
    sd         $t0, 0x118($k0)
    mfc0       $t0, $1
    nop
    sd         $t0, 0x120($k0)
    mfc0       $t0, $2
    nop
    sd         $t0, 0x128($k0)
    mfc0       $t0, $3
    nop
    sd         $t0, 0x130($k0)
    mfc0       $t0, $4
    nop
    sd         $t0, 0x138($k0)
    mfc0       $t0, $5
    nop
    sd         $t0, 0x140($k0)
    mfc0       $t0, $6
    nop
    sd         $t0, 0x148($k0)
    mfc0       $t0, $7
    nop
    sd         $t0, 0x150($k0)
    mfc0       $t0, $8
    nop
    sd         $t0, 0x158($k0)
    mfc0       $t0, $9
    nop
    sd         $t0, 0x160($k0)
    mfc0       $t0, $10
    nop
    sd         $t0, 0x168($k0)
    mfc0       $t0, $11
    nop
    sd         $t0, 0x170($k0)
    mfc0       $t0, $12
    nop
    sd         $t0, 0x178($k0)
    mfc0       $t0, $13
    nop
    sd         $t0, 0x180($k0)
    mfc0       $t0, $14
    nop
    sd         $t0, 0x188($k0)
    mfc0       $t0, $15
    nop
    sd         $t0, 0x190($k0)
    mfc0       $t0, $16
    nop
    sd         $t0, 0x198($k0)
    mfc0       $t0, $17
    nop
    sd         $t0, 0x1A0($k0)
    mfc0       $t0, $18
    nop
    sd         $t0, 0x1A8($k0)
    mfc0       $t0, $19
    nop
    sd         $t0, 0x1B0($k0)
    mfc0       $t0, $20
    nop
    sd         $t0, 0x1B8($k0)
    mfc0       $t0, $21
    nop
    sd         $t0, 0x1C0($k0)
    mfc0       $t0, $22
    nop
    sd         $t0, 0x1C8($k0)
    mfc0       $t0, $23
    nop
    sd         $t0, 0x1D0($k0)
    mfc0       $t0, $24
    nop
    sd         $t0, 0x1D8($k0)
    mfc0       $t0, $25
    nop
    sd         $t0, 0x1E0($k0)
    mfc0       $t0, $26
    nop
    sd         $t0, 0x1E8($k0)
    mfc0       $t0, $27
    nop
    sd         $t0, 0x1F0($k0)
    mfc0       $t0, $28
    nop
    sd         $t0, 0x1F8($k0)
    mfc0       $t0, $29
    nop
    sd         $t0, 0x200($k0)
    mfc0       $t0, $30
    nop
    sd         $t0, 0x208($k0)
    mfc0       $t0, $31
    nop
    sd         $t0, 0x210($k0)
    ld         $t0, 0x178($k0)
    lui        $t1, (0x20000000 >> 16)
    and        $t1, $t1, $t0
    beqz       $t1, .L80009818
    nop
    cfc1       $t0, $0
    nop
    sw         $t0, 0x318($k0)
    cfc1       $t0, $31
    nop
    sw         $t0, 0x31C($k0)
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
    ld         $t0, 0x178($k0)
    nop
    andi       $t0, $t0, 0x4
    bnez       $t0, .L80009838
    nop
    ld         $t0, 0x188($k0)
    j          .L80009840
    nop
  .L80009838:
    ld         $t0, 0x208($k0)
    nop
  .L80009840:
    sd         $t0, 0x110($k0)
    jr         $ra
    nop
endlabel host_save_context
    nop
