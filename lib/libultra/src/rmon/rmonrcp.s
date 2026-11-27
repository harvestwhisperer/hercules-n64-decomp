.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

nonmatching __rmonRCPrunning, 0x24

glabel __rmonRCPrunning
    addu       $v0, $zero, $zero
    lui        $t0, %hi(SP_STATUS_REG)
    lw         $t0, %lo(SP_STATUS_REG)($t0)
    andi       $t0, $t0, 0x3
    bnez       $t0, .L800A62FC
    nop
    ori        $v0, $v0, 0x1
  .L800A62FC:
    jr         $ra
    nop
endlabel __rmonRCPrunning

nonmatching __rmonIdleRCP, 0x44

glabel __rmonIdleRCP
    lui        $a0, %hi(SP_DMA_BUSY_REG)
    ori        $a0, $a0, %lo(SP_DMA_BUSY_REG)
  .L800A630C:
    lw         $v0, 0x0($a0)
    bnez       $v0, .L800A630C
    nop
    addiu      $a1, $zero, 0x82
    lui        $a0, %hi(SP_STATUS_REG)
    ori        $a0, $a0, %lo(SP_STATUS_REG)
    sw         $a1, 0x0($a0)
  .L800A6328:
    lui        $a0, %hi(SP_STATUS_REG)
    ori        $a0, $a0, %lo(SP_STATUS_REG)
    lw         $v0, 0x0($a0)
    andi       $v0, $v0, 0x3
    beqz       $v0, .L800A6328
    nop
    jr         $ra
    nop
endlabel __rmonIdleRCP

nonmatching __rmonStepRCP, 0x14

glabel __rmonStepRCP
    lui        $a0, %hi(SP_STATUS_REG)
    ori        $a0, $a0, %lo(SP_STATUS_REG)
    addiu      $a1, $zero, 0xC5
    b          .L800A6328
    sw        $a1, 0x0($a0)
endlabel __rmonStepRCP

nonmatching __rmonRunRCP, 0x24

glabel __rmonRunRCP
    lui        $a0, %hi(MI_INTR_MASK_REG)
    ori        $a0, $a0, %lo(MI_INTR_MASK_REG)
    addiu      $a1, $zero, 0x2
    sw         $a1, 0x0($a0)
    lui        $a0, %hi(SP_STATUS_REG)
    ori        $a0, $a0, %lo(SP_STATUS_REG)
    addiu      $a1, $zero, 0x125
    jr         $ra
    sw        $a1, 0x0($a0)
endlabel __rmonRunRCP
