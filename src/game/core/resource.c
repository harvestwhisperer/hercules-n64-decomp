#include "common.h"
#include "types/geometry.h"
#include "types/model.h"
#include "types/resource.h"
#include "ultra64.h"

#define RSC_SLOT_COUNT 2230  /* resource slots, indexed by resource ID */
#define MODEL_SLOT_COUNT 615   /* model slots */

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
s32 gModelSlotBoundsMax[0x267][3]; /* bounding box maximum */
s32 gModelSlotBoundsMin[0x267][3]; /* bounding box minimum */
s32 D_800F68BC;
s32 D_800F68C0[400];
GeomTri *gModelSlotTris[0x267]; /* collision triangles */
s32 *gTexBank; /* current level texture bank */
s32 gModelSlotTriCount[0x267]; /* triangle count */
s8 (*gModelSlotTriBounds[0x267])[4]; /* per triangle: x min, x max, z min, z max, in units of 128 */
Gfx *gModelSlotDL[MODEL_SLOT_COUNT]; /* model display list (after the model file) */
s32 D_800F957C;
s32 D_800F9580[4];
s32 gTexBankBytes[4]; /* bytes of texture banks loaded */
s32 gModelBytes[1]; /* bytes of model slot buffers kept */
s32 gModelTriCount; /* triangles emitted by the current model conversion */
s32 D_800F95A8[2];
Vtx *gModelSlotVtx[0x267]; /* vertices */
s32 gModelSlotRsc[0x267]; /* resource ID loaded in each model slot */
ResourceSlot gResources[RSC_SLOT_COUNT]; /* loaded resources, by resource ID */
FIELD_SYMBOL(D_800F3ED0, gModelSlotBoundsMax, 0xFC0);

#include "src/game/core/resource.h"
#include "src/game/world/geometry.h"
#include "src/game/core/heap.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/core/main.h"
#include "src/game/core/rsc.h"
#include "src/game/gfx/model.h"

/* Rounds a byte count or address up to a multiple of n (a power of two). */
#define ROUND_UP(x, n) (((x) & ((n) - 1)) ? ((x) & ~((n) - 1)) + (n) : (x))

static u32 D_800AC6F0[2] = { 0 };
/* animation slots: [0] ska resource ID, [3] Resource_LoadSka arg2 */
static s32 gSkaSlots[380][4] = {
    { 0, 0, 0, 0 },
};
static s32 gTexList[1][2] = { { 0, 0 } }; /* [0] resource ID, [1] flags (low 3 bits read) */
s32 gAllocTag = 0; /* tag stored in each new heap block */

/* Clears the model slot tables. */
void ModelSlots_Clear(void) {
    memset((char *)gModelSlotDL, 0, sizeof(gModelSlotDL));
    memset((char *)gModelSlotRsc, 0, sizeof(gModelSlotRsc));
}

/* Loads model resource `id` into model slot `slot`. */
s32 Resource_LoadModel(s32 slot, s32 id) {
    ModelSlot_Load(slot, id, 0, 0, 1);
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

static const char sInstancingFailedFmt[] = "Instancing failed on file: %d";
static const char sRspDecodeNoMemMsg[] = "RSP decode exceeds available memory";

/* Returns the size of resource `id`. */
s32 Resource_GetSize(s32 id) {
    return gResources[id].size;
}

s32 TexList_GetRenderClass(s32 i) {
    return gTexList[i][1] & 7;
}

/* Returns the display list of model slot `slot`. */
Gfx *ModelSlot_GetDL(s32 slot) {
    return gModelSlotDL[slot];
}

void func_8001B010(void) {
}

/* Loads model resource `id` into model slot `slot`, converted with Model_Convert. */
void Resource_LoadModelMode0(s32 slot, s32 id, s32 arg2, s32 arg3) {
    ModelSlot_Load(slot, id, arg2, arg3, 0);
}

void *TexList_GetData(s32 i) {
    return rsc_get_data(gTexList[i][0]);
}

/* Copies model slot `from` into model slot `slot`. */
#define MODEL_SLOT_COPY(slot, from)                         \
    gModelSlotVtx[slot] = gModelSlotVtx[from];                    \
    gModelSlotBoundsMin[slot][0] = gModelSlotBoundsMin[from][0];              \
    gModelSlotBoundsMin[slot][1] = gModelSlotBoundsMin[from][1];              \
    gModelSlotBoundsMin[slot][2] = gModelSlotBoundsMin[from][2];              \
    gModelSlotBoundsMax[slot][0] = gModelSlotBoundsMax[from][0];              \
    gModelSlotBoundsMax[slot][1] = gModelSlotBoundsMax[from][1];              \
    gModelSlotBoundsMax[slot][2] = gModelSlotBoundsMax[from][2];              \
    gModelSlotTriBounds[slot] = gModelSlotTriBounds[from];                    \
    gModelSlotTris[slot] = gModelSlotTris[from];                    \
    gModelSlotTriCount[slot] = gModelSlotTriCount[from]

/*
 * Loads model resource `id` into model slot `slot` and converts it to a display list
 * (Model_ConvertMode2 if `mode` is 2, else Model_Convert). If `id` is already loaded the slot shares
 * the slot that holds it. With `withBuffers`, reserves the gModelSlotTriBounds/gModelSlotTris buffers and
 * fills them (Geom_BuildModelTris). The display list is then moved down over the command stream and
 * the heap block shrunk to fit. Returns `slot`.
 */
s32 ModelSlot_LoadWithGeom(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode, s32 withBuffers) {
    u8 unused[32];
    s32 from;
    s32 i;
    s32 size;
    s32 extra;
    ModelHeader *model;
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
            fatal_error((char *)sInstancingFailedFmt, id);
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
        gModelSlotTriBounds[slot] = (void *)end;
        end += gModelSlotTriCount[slot] * 4;
        gModelSlotTris[slot] = (void *)end;
        end += gModelSlotTriCount[slot] * 8;
        Geom_BuildModelTris(model, gModelSlotTriBounds[slot], gModelSlotTris[slot]);
    } else {
        gModelSlotTriBounds[slot] = NULL;
        gModelSlotTris[slot] = NULL;
    }
    if (end - ((u8 *)model + size) > extra) {
        fatal_error((char *)sRspDecodeNoMemMsg);
    }
    if (gap > 0) {
        memmove((char *)cmds, (char *)gModelSlotDL[slot], end - (u8 *)gModelSlotDL[slot]);
        gModelSlotDL[slot] = (Gfx *)((u8 *)gModelSlotDL[slot] - gap);
        gModelSlotTriBounds[slot] = (void *)((u8 *)gModelSlotTriBounds[slot] - gap);
        gModelSlotTris[slot] = (void *)((u8 *)gModelSlotTris[slot] - gap);
        end -= gap;
    }
    end = (u8 *)ROUND_UP((s32)end, 0x10);
    Heap_Shrink(model, end - (u8 *)model);
    gModelBytes[0] += end - (u8 *)model;
    return slot;
}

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

/*
 * Loads sector `sector` from model resource `id`: vertex i of the polygon is the vertex whose
 * color byte 0 is i; (x, z) are kept and the polygon is closed by repeating the first point.
 * Vertex 0 gives the sector number and gSectors weather, vertex 1 cameraPreset (-1 for 0).
 */
void Sector_Load(s32 sector, s32 id, s32 arg2) {
    s32 found = FALSE;
    s32 size;
    s32 extra;
    ModelHeader *model;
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
    model->textures = (ModelTexture *)((u8 *)model->textures + (u32)model);
    model->commands += (u32)model;
    model->vertices = (Vtx *)((u8 *)model->vertices + (u32)model);
    model->nodes = (ModelNode *)((u8 *)model->nodes + (u32)model);
    count = model->vtxCount + 1;
    verts = (Vtx_t *)model->vertices;
    points = malloc(count * 8);
    gSectors[sector].count = count;
    gSectors[sector].points = points;
    gSectors[sector].kind = arg2;
    gSectors[sector].id = 999;
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1; j++) {
            vtx = &verts[j];
            if (vtx->cn[0] == i) {
                points[i][0] = vtx->ob[0];
                points[i][1] = vtx->ob[2];
                found = TRUE;
                if (i == 0) {
                    gSectors[sector].id = vtx->cn[1];
                    gSectors[sector].weather = vtx->cn[2];
                } else if (i == 1) {
                    if (vtx->cn[1] != 0) {
                        gSectors[sector].cameraPreset = vtx->cn[1];
                    } else {
                        gSectors[sector].cameraPreset = -1;
                    }
                }
                break;
            }
        }
        if (!found) {
            fatal_error("Sector[%d] pt %d not found!\n", gSectors[sector].id, i);
        } else {
            found = FALSE;
        }
    }
    points[count - 1][0] = points[0][0];
    points[count - 1][1] = points[0][1];
    free(model);
}

/* ModelSlot_LoadWithGeom without the extra buffers or the display list move; returns at once if the slot
 * already holds `id`. */
s32 ModelSlot_Load(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode) {
    u8 unused[32];
    s32 from;
    s32 i;
    s32 size;
    s32 extra;
    ModelHeader *model;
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
            fatal_error((char *)sInstancingFailedFmt, id);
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
    gModelSlotTriBounds[slot] = NULL;
    gModelSlotTris[slot] = NULL;
    if (end - ((u8 *)model + size) > extra) {
        fatal_error((char *)sRspDecodeNoMemMsg);
    }
    Heap_Shrink(model, end - (u8 *)model);
    gModelBytes[0] += end - (u8 *)model;
    return slot;
}

/* Makes resource `id` the current level texture bank. */
void TexBank_Set(s32 id) {
    gTexBank = rsc_get_data(id);
    gTexBankBytes[0] += Resource_GetSize(id);
}

/* Returns entry `i` of the current texture bank. */
void *TexBank_Get(s32 i) {
    return gTexBank + (gTexBank[i + 1] >> 2);
}
