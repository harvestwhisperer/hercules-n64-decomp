#ifndef TYPES_MOJO_H
#define TYPES_MOJO_H

#include "ultra64.h"
#include "macros.h"

/* Chunk of a `mojo` level resource (docs/resources.md): after the "MOJO" magic, chunks follow
 * each other until type 0xFFFF. Parsed by Mojo_LoadLevel (src/game/world/mojo). */
typedef struct MojoChunk {
    /* 0x00 */ u16 type;
    /* 0x02 */ u16 size; /* bytes, header included; bit 0 ignored */
    /* 0x04 */ union {
        s32 value;              /* 0x04 draw class, 0x31 actor type, 0x52 argument */
        s32 vec[3];             /* 0x02 rotation (degrees); 0x12, 0x24, 0x33, 0x53 position */
        struct {
            s32 key;
            s32 value;
        } prop;                 /* 0x03 property of the object being built */
        struct {
            char name[10];      /* name[0] and name[2] select the handling */
            u16 resId;          /* model resource */
        } object;               /* 0x11, 0x21, 0x22 */
    } u;
} MojoChunk;

/* The eleven object parameters at Object 0x2C..0x54 (MojoVars.p) that MOJO properties 11..21 set (Mojo_SetProperty);
 * copied as one block by Actor_SetParams. */
typedef struct MojoParams {
    /* 0x00 */ s32 p[11];
} MojoParams;
SIZE_ASSERT(MojoParams, 0x2C);

#endif
