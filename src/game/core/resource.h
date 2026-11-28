#ifndef SRC_GAME_CORE_RESOURCE_H
#define SRC_GAME_CORE_RESOURCE_H

#include "ultra64.h"
#include "types/geometry.h"

extern s32 gAllocTag; /* tag stored in each new heap block */
extern s32 gModelSlotRsc[0x267]; /* resource ID loaded in each model slot */

/* Per model slot, filled by Model_Convert (bounds, vertices, triangle count) and by
 * ModelSlot_LoadWithGeom with buffers (collision triangles and their bounds, Geom_BuildModelTris). */
extern s32 gModelSlotBoundsMax[0x267][3];          /* bounding box maximum */
extern s32 gModelSlotBoundsMin[0x267][3];          /* bounding box minimum */
extern GeomTri *gModelSlotTris[0x267];   /* collision triangles */
extern s32 gModelSlotTriCount[0x267];             /* triangle count */
extern s8 (*gModelSlotTriBounds[0x267])[4];        /* per triangle: x min, x max, z min, z max, in units of 128 */
extern Vtx *gModelSlotVtx[0x267];            /* vertices */

void ModelSlots_Clear(void);
s32 Resource_LoadModel(s32 slot, s32 id);
s32 Resource_LoadSka(s32 slot, s32 id, s32 arg2);
void *Resource_GetSka(s32 slot);
void *Resource_Read(s32 id, s32 *sizeOut);
void Resource_SetLoaded(s32 id, void *data, s32 size);
void Resource_Free(s32 id);
void SetAllocTag(s32 tag);
s32 GetAllocTag(void);
void Resource_FreeTag(s32 tag);
void Resource_FreeAll(void);
void Resource_Init(void);
s32 Resource_Load(s32 id);
void *Resource_GetLoaded(s32 id);
void *rsc_get_data(s32 id);
s32 Resource_GetSize(s32 id);
s32 TexList_GetRenderClass(s32 i);
Gfx *ModelSlot_GetDL(s32 slot);
void func_8001B010(void);
void Resource_LoadModelMode0(s32 slot, s32 id, s32 arg2, s32 arg3);
void *TexList_GetData(s32 i);
s32 ModelSlot_LoadWithGeom(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode, s32 withBuffers);
void Sector_Translate(s32 sector, s32 dx, s32 dz);
void Sector_Load(s32 sector, s32 id, s32 arg2);
s32 ModelSlot_Load(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode);
void TexBank_Set(s32 id);
void *TexBank_Get(s32 i);

#endif
