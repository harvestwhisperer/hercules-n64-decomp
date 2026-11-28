#ifndef TYPES_AUDIO_H
#define TYPES_AUDIO_H

/* Audio and rumble thread commands, song table entries. */

#include "ultra64.h"
#include "macros.h"

/* Audio thread command (src/game/core/audio ring of 16, posted by Audio_SendCmd). */
typedef struct ThreadCmd {
    /* 0x0 */ s32 cmd;
    /* 0x4 */ s32 arg;
} ThreadCmd;
SIZE_ASSERT(ThreadCmd, 0x8);

/* Rumble motor command (src/game/core/cont, posted by Rumble_MotorOn / Rumble_MotorOff). */
typedef struct MotorCmd {
    /* 0x0 */ s16 start;    /* 1 = start, 0 = stop */
    /* 0x4 */ s32 port;
} MotorCmd;
SIZE_ASSERT(MotorCmd, 0x8);

/* Song in the cartridge (src/game/core/audio table of 18): cartridge start/end, size filled at init. */
typedef struct SongEntry {
    /* 0x0 */ u32 start;
    /* 0x4 */ u32 end;
    /* 0x8 */ s32 size;
} SongEntry;
SIZE_ASSERT(SongEntry, 0xC);

#endif
