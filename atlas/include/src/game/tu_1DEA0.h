#ifndef SRC_GAME_TU_1DEA0_H
#define SRC_GAME_TU_1DEA0_H

#include "ultra64.h"

extern s32 D_80103918[]; /* per controller: rumble motor running */

void Rumble_MotorOn(s32 port);
void Rumble_MotorOff(s32 port);
extern s32 D_801033C0;

void func_8001D580(s32 arg0);
u8 func_8001D5E4(s32 arg0);
void func_8001D6D4(void);
s32 func_8001E378(void);
s32 func_8001E3CC(void);
s32 func_8001E454(void);
s32 func_8001E5C8(void);
s32 func_8001E604(void);
s32 func_8001E6A4(void);
s32 func_8001E6B4(void);
s32 func_8001E6CC(s32 arg0);
s32 func_8001E718(s32 arg0);
#endif
