#include "common.h"
#include "types/unknown.h"
#include "src/game/resource.h"
#include "src/game/geometry.h"
#include "src/game/heap.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/main.h"
#include "src/game/rsc.h"
#include "src/game/model.h"

#define RSC_SLOT_COUNT 0x8B6   /* resource slots, indexed by resource ID */
#define MODEL_SLOT_COUNT 0x267 /* model slots */

/* Rounds a byte count or address up to a multiple of n (a power of two). */
#define ROUND_UP(x, n) (((x) & ((n) - 1)) ? ((x) & ~((n) - 1)) + (n) : (x))

extern s32 gSkaSlots[][4];     /* animation slots: [0] ska resource ID, [3] Resource_LoadSka arg2 */
extern s32 D_800ADEB8[][2];     /* [0] resource ID, [1] flags (low 3 bits read) */

extern s32 D_800F2F10[MODEL_SLOT_COUNT][3];
extern s32 D_800F4BE8[MODEL_SLOT_COUNT][3];
extern u8 *D_800F8240[MODEL_SLOT_COUNT];   /* model buffer after the display list, 4 bytes per D_800F78A0 */
extern u8 *D_800F6F00[MODEL_SLOT_COUNT];   /* model buffer after D_800F8240, 8 bytes per D_800F78A0 */
extern s32 *gTexBank;                    /* current level texture bank */
extern s32 D_800F78A0[MODEL_SLOT_COUNT];
extern Gfx *gModelSlotDL[MODEL_SLOT_COUNT];  /* model display list (after the model file) */
extern s32 gTexBankBytes[4];                  /* bytes of texture banks loaded */
extern s32 gModelBytes[4];                  /* bytes of model slot buffers kept */
extern s32 D_800F95B0[MODEL_SLOT_COUNT];
extern s32 gModelSlotRsc[MODEL_SLOT_COUNT];   /* resource ID loaded in each model slot */
extern Unk_800FA8F0 gResources[RSC_SLOT_COUNT]; /* loaded resources, by resource ID */

/* Clears the model slot tables. */
void ModelSlots_Clear(void) {
    memset((char *)gModelSlotDL, 0, sizeof(gModelSlotDL));
    memset((char *)gModelSlotRsc, 0, sizeof(gModelSlotRsc));
}

/* Loads model resource `id` into model slot `slot`. */
s32 Resource_LoadModel(s32 slot, s32 id) {
    func_8001B828(slot, id, 0, 0, 1);
    return TRUE;
}

/* Loads ska resource `id` into animation slot `slot`. */
s32 Resource_LoadSka(s32 slot, s32 id, s32 arg2) {
    gSkaSlots[slot][0] = Resource_Load(id);
    gSkaSlots[slot][3] = arg2;
    return TRUE;
}

/* Returns the ska data of animation slot `slot`. */
void *Resource_GetSka(s32 slot) {
    return rsc_get_data(gSkaSlots[slot][0]);
}

/* Reads resource `id` into a new heap block; returns it and its size in *sizeOut. */
void *Resource_Read(s32 id, s32 *sizeOut) {
    s32 size = Rsc_GetSize(id);
    void *data = malloc(size);

    Rsc_Read(id, data);
    *sizeOut = size;
    return data;
}

/* Records resource `id` as loaded at `data`, tagged with the current allocation tag. */
void Resource_SetLoaded(s32 id, void *data, s32 size) {
    gResources[id].data = data;
    gResources[id].size = size;
    gResources[id].tag = gAllocTag;
}

/* Frees resource `id`. */
void Resource_Free(s32 id) {
    free(gResources[id].data);
    gResources[id].data = NULL;
    gResources[id].tag = 0;
}

void SetAllocTag(s32 tag) {
    gAllocTag = tag;
}

s32 GetAllocTag(void) {
    return gAllocTag;
}

/* Frees every resource and heap block allocated with `tag`. */
void Resource_FreeTag(s32 tag) {
    s32 i;

    for (i = 0; i < RSC_SLOT_COUNT; i++) {
        if (gResources[i].tag == tag) {
            free(gResources[i].data);
            gResources[i].data = NULL;
            gResources[i].tag = 0;
        }
    }
    Heap_FreeTag(tag);
}

/* Frees every resource. */
void Resource_FreeAll(void) {
    s32 i;

    for (i = 0; i < RSC_SLOT_COUNT; i++) {
        free(gResources[i].data);
        gResources[i].data = NULL;
        gResources[i].tag = 0;
    }
}

/* Clears the resource table. */
void Resource_Init(void) {
    s32 i;

    for (i = 0; i < RSC_SLOT_COUNT; i++) {
        gResources[i].data = NULL;
        gResources[i].tag = 0;
        gResources[i].size = 0;
    }
}

/* Loads resource `id` unless it is loaded already; returns `id`. */
s32 Resource_Load(s32 id) {
    s32 size;

    if (gResources[id].data == NULL) {
        Resource_Read(id, &size);
    }
    return id;
}

/* Returns the data of resource `id`, NULL if it is not loaded. */
void *Resource_GetLoaded(s32 id) {
    return gResources[id].data;
}

/* Returns the data of resource `id`; fatal if it is not loaded. */
void *rsc_get_data(s32 id) {
    void *data = gResources[id].data;

    if (id < 0 || data == NULL) {
        fatal_error("NULL guid(%d) %s %d", id, "D:/Dev/Hercules/RESOURCE.c", 331);
    }
    return data;
}

static const char D_800012C0[] = "Instancing failed on file: %d";
static const char D_800012E0[] = "RSP decode exceeds available memory";

/* Returns the size of resource `id`. */
s32 Resource_GetSize(s32 id) {
    return gResources[id].size;
}

s32 func_8001AFE0(s32 i) {
    return D_800ADEB8[i][1] & 7;
}

/* Returns the display list of model slot `slot`. */
Gfx *ModelSlot_GetDL(s32 slot) {
    return gModelSlotDL[slot];
}

void func_8001B010(void) {
}

/* Loads model resource `id` into model slot `slot`, converted with Model_Convert. */
void func_8001B018(s32 slot, s32 id, s32 arg2, s32 arg3) {
    func_8001B828(slot, id, arg2, arg3, 0);
}

void *func_8001B038(s32 i) {
    return rsc_get_data(D_800ADEB8[i][0]);
}

/* Copies model slot `from` into model slot `slot`. */
#define MODEL_SLOT_COPY(slot, from)                         \
    D_800F95B0[slot] = D_800F95B0[from];                    \
    D_800F4BE8[slot][0] = D_800F4BE8[from][0];              \
    D_800F4BE8[slot][1] = D_800F4BE8[from][1];              \
    D_800F4BE8[slot][2] = D_800F4BE8[from][2];              \
    D_800F2F10[slot][0] = D_800F2F10[from][0];              \
    D_800F2F10[slot][1] = D_800F2F10[from][1];              \
    D_800F2F10[slot][2] = D_800F2F10[from][2];              \
    D_800F8240[slot] = D_800F8240[from];                    \
    D_800F6F00[slot] = D_800F6F00[from];                    \
    D_800F78A0[slot] = D_800F78A0[from]

#ifdef NON_MATCHING
/*
 * Loads model resource `id` into model slot `slot` and converts it to a display list
 * (Model_ConvertMode2 if `mode` is 2, else Model_Convert). If `id` is already loaded the slot shares
 * the slot that holds it. With `withBuffers`, reserves the D_800F8240/D_800F6F00 buffers and
 * fills them (Geom_BuildModelTris). The display list is then moved down over the command stream and
 * the heap block shrunk to fit. Returns `slot`.
 * Differs only in the register of the display list pointer stored after the model.
 */
s32 func_8001B068(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode, s32 withBuffers) {
    u8 unused[0x20];
    s32 from;
    s32 i;
    s32 size;
    s32 extra;
    Unk_8001B5A4 *model;
    u8 *end;
    u8 *cmds;
    s32 gap;

    if (Resource_GetLoaded(id) != NULL) {
        from = -1;
        for (i = 0; i < MODEL_SLOT_COUNT; i++) {
            if (gModelSlotRsc[i] == id) {
                from = i;
                gModelSlotDL[slot] = gModelSlotDL[i];
                break;
            }
        }
        if (from == -1) {
            fatal_error(D_800012C0, id);
        }
        MODEL_SLOT_COPY(slot, from);
        gModelSlotRsc[slot] = id;
        return slot;
    }

    size = Rsc_GetSize(id);
    if (size / 1024 < 2) {
        extra = 0x1C00;
    } else {
        extra = (size / 1024 + 5) << 10;
    }
    model = malloc(size + extra);
    size = Rsc_Read(id, model);
    gModelSlotRsc[slot] = Resource_Load(id);
    size = ROUND_UP(size, 0x40);
    gModelSlotDL[slot] = (Gfx *)((u8 *)model + size);
    switch (mode) {
        case 0:
        case 1:
        default:
            end = Model_Convert(slot, model, (u8 *)model + size);
            break;
        case 2:
            end = Model_ConvertMode2(slot, model, (u8 *)model + size);
            break;
    }

    cmds = (u8 *)ROUND_UP((s32)model->commands, 0x40);
    gap = (u8 *)gModelSlotDL[slot] - cmds;
    if (withBuffers) {
        end = (u8 *)ROUND_UP((s32)end, 4);
        D_800F8240[slot] = end;
        end += D_800F78A0[slot] * 4;
        D_800F6F00[slot] = end;
        end += D_800F78A0[slot] * 8;
        Geom_BuildModelTris(model, D_800F8240[slot], D_800F6F00[slot]);
    } else {
        D_800F8240[slot] = NULL;
        D_800F6F00[slot] = NULL;
    }
    if (end - ((u8 *)model + size) > extra) {
        fatal_error(D_800012E0);
    }
    if (gap > 0) {
        memmove((char *)cmds, (char *)gModelSlotDL[slot], end - (u8 *)gModelSlotDL[slot]);
        gModelSlotDL[slot] = (Gfx *)((u8 *)gModelSlotDL[slot] - gap);
        D_800F8240[slot] -= gap;
        D_800F6F00[slot] -= gap;
        end -= gap;
    }
    end = (u8 *)ROUND_UP((s32)end, 0x10);
    Heap_Shrink(model, end - (u8 *)model);
    gModelBytes[0] += end - (u8 *)model;
    return slot;
}
#else
INCLUDE_ASM("src/game/resource", func_8001B068);
#endif

/* Moves the points of sector `sector` by (dx, dz). */
void Sector_Translate(s32 sector, s32 dx, s32 dz) {
    s32 count;
    s32 (*points)[2];
    s32 i;

    if (sector < 0 || sector >= gSectorMax + 1) {
        fatal_error("Sector out of range:%d\n", sector);
    }
    count = gSectors[sector].count;
    points = gSectors[sector].points;
    for (i = 0; i < count; i++) {
        points[i][0] += dx;
        points[i][1] += dz;
    }
}

#ifdef NON_MATCHING
/*
 * Loads sector `sector` from model resource `id`: vertex i of the polygon is the vertex whose
 * color byte 0 is i; (x, z) are kept and the polygon is closed by repeating the first point.
 * Vertex 0 gives the sector number and gSectors unk_0C, vertex 1 unk_10 (-1 for 0).
 * Differs in the inner loop's vertex pointer registers.
 */
void Sector_Load(s32 sector, s32 id, s32 arg2) {
    s32 found = FALSE;
    s32 size;
    s32 extra;
    Unk_8001B5A4 *model;
    Vtx_t *verts;
    Vtx_t *vtx;
    s32 count;
    s32 (*points)[2];
    s32 i;
    s32 j;

    size = Rsc_GetSize(id);
    extra = (size / 1024 < 2) ? 0x1C00 : (size / 1024 + 5) << 10;
    model = malloc(size + extra);
    Rsc_Read(id, model);
    if (model->version != 0x103) {
        fatal_error("wrong rsp vers. Need:%d Is:%d\n", 0x103, model->version);
    }
    model->textures += (u32)model;
    model->commands += (u32)model;
    model->vertices += (u32)model;
    model->nodes += (u32)model;
    count = model->vtxCount + 1;
    verts = (Vtx_t *)model->vertices;
    points = malloc(count * 8);
    gSectors[sector].count = count;
    gSectors[sector].points = points;
    gSectors[sector].unk_08 = arg2;
    gSectors[sector].id = 999;
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1; j++) {
            vtx = &verts[j];
            if (vtx->cn[0] == i) {
                points[i][0] = vtx->ob[0];
                points[i][1] = vtx->ob[2];
                found = TRUE;
                switch (i) {
                    case 1:
                        if (vtx->cn[1] != 0) {
                            gSectors[sector].unk_10 = vtx->cn[1];
                        } else {
                            gSectors[sector].unk_10 = -1;
                        }
                        break;
                    case 0:
                        gSectors[sector].id = vtx->cn[1];
                        gSectors[sector].unk_0C = vtx->cn[2];
                        break;
                }
                break;
            }
        }
        if (found) {
            found = FALSE;
        } else {
            fatal_error("Sector[%d] pt %d not found!\n", gSectors[sector].id, i);
        }
    }
    points[count - 1][0] = points[0][0];
    points[count - 1][1] = points[0][1];
    free(model);
}
#else
INCLUDE_ASM("src/game/resource", Sector_Load);
#endif

#ifdef NON_MATCHING
/* func_8001B068 without the extra buffers or the display list move; returns at once if the slot
 * already holds `id`. Differs only in the register of the display list pointer. */
s32 func_8001B828(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode) {
    u8 unused[0x20];
    s32 from;
    s32 i;
    s32 size;
    s32 extra;
    Unk_8001B5A4 *model;
    u8 *end;

    if (Resource_GetLoaded(id) != NULL) {
        if (gModelSlotRsc[slot] == id) {
            return slot;
        }
        from = -1;
        for (i = 0; i < MODEL_SLOT_COUNT; i++) {
            if (gModelSlotRsc[i] == id) {
                if (slot == i) {
                    return slot;
                }
                from = i;
                gModelSlotDL[slot] = gModelSlotDL[i];
                break;
            }
        }
        if (from == -1) {
            fatal_error(D_800012C0, id);
        }
        MODEL_SLOT_COPY(slot, from);
        gModelSlotRsc[slot] = id;
        return slot;
    }

    size = Rsc_GetSize(id);
    if (size / 1024 < 2) {
        extra = 0x1C00;
    } else {
        extra = (size / 1024 + 5) << 10;
    }
    model = malloc(size + extra);
    size = Rsc_Read(id, model);
    gModelSlotRsc[slot] = Resource_Load(id);
    size = ROUND_UP(size, 0x40);
    gModelSlotDL[slot] = (Gfx *)((u8 *)model + size);
    switch (mode) {
        case 0:
        case 1:
        default:
            end = Model_Convert(slot, model, (u8 *)model + size);
            break;
        case 2:
            end = Model_ConvertMode2(slot, model, (u8 *)model + size);
            break;
    }
    D_800F8240[slot] = NULL;
    D_800F6F00[slot] = NULL;
    if (end - ((u8 *)model + size) > extra) {
        fatal_error(D_800012E0);
    }
    Heap_Shrink(model, end - (u8 *)model);
    gModelBytes[0] += end - (u8 *)model;
    return slot;
}
#else
INCLUDE_ASM("src/game/resource", func_8001B828);
#endif

/* Makes resource `id` the current level texture bank. */
void TexBank_Set(s32 id) {
    gTexBank = rsc_get_data(id);
    gTexBankBytes[0] += Resource_GetSize(id);
}

/* Returns entry `i` of the current texture bank. */
void *TexBank_Get(s32 i) {
    return gTexBank + (gTexBank[i + 1] >> 2);
}
