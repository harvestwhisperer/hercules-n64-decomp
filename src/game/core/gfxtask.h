#ifndef SRC_GAME_CORE_GFXTASK_H
#define SRC_GAME_CORE_GFXTASK_H

#include "ultra64.h"
#include "types/sched.h"

#if defined(VERSION_PAL)
extern s32 gPreNmi; /* set by prenmi_proc after blanking the screen */
#endif

void Gfx_InitTaskMsgs(s32 arg0);
void Gfx_InitClient(Sched *sc);
void Gfx_WaitFrame(void);
void Gfx_SendTask(ScTask *task, Gfx *dl, s32 size, s32 ucode, s32 flags);

#endif
