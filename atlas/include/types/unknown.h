#ifndef TYPES_UNKNOWN_H
#define TYPES_UNKNOWN_H

#include "ultra64.h"
#include "macros.h"

/* Audio thread command (src/game/audio ring of 16, posted by Audio_SendCmd). */
typedef struct Unk_80104440 {
    /* 0x0 */ s32 cmd;
    /* 0x4 */ s32 arg;
} Unk_80104440;
SIZE_ASSERT(Unk_80104440, 0x8);

/* Song in the cartridge (src/game/audio table of 18): cartridge start/end, size filled at init. */
typedef struct Unk_800B4A54 {
    /* 0x0 */ u32 start;
    /* 0x4 */ u32 end;
    /* 0x8 */ s32 size;
} Unk_800B4A54;
SIZE_ASSERT(Unk_800B4A54, 0xC);

#endif
