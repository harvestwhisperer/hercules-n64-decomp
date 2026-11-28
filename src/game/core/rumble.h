#ifndef SRC_GAME_CORE_RUMBLE_H
#define SRC_GAME_CORE_RUMBLE_H

#include "ultra64.h"

/* Rumble pulse thread: a 25 ms timer tick drives the controller-0 rumble motor on/off pattern. */
void Rumble_Init(void);
void Rumble_SendCmd(s32 cmd, s32 arg);
void Rumble_ThreadMain(void *arg);

#endif
