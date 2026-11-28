#ifndef TYPES_PAUSE_H
#define TYPES_PAUSE_H

/* Pause menu. */

#include "ultra64.h"
#include "macros.h"
#include "types/object.h"

/* Debug menu: title and up to 20 entries (src/game/ui/pause: gPauseMenu "PAUSED", the level selects
 * gLevelSelect1, gLevelSelect2, gLevelSelect3), drawn by PauseMenu_Draw. */
typedef struct PauseMenu {
    /* 0x000 */ s32 count;
    /* 0x004 */ char title[0x14];
    /* 0x018 */ struct {
        /* 0x00 */ char name[0x14];
        /* 0x14 */ s32 arg;                          /* level selects: area */
        /* 0x18 */ void (*func)(struct Object *obj); /* run on A */
    } items[20];
} PauseMenu;
SIZE_ASSERT(PauseMenu, 0x248);

#endif
