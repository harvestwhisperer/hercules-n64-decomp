#ifndef SRC_GAME_WORLD_LEVEL_H
#define SRC_GAME_WORLD_LEVEL_H

#include "ultra64.h"
#include "types/object.h"
#include "types/actor.h"

extern LevelInfo gLevelTable[64]; /* by area */

void Level_SetupEnvironment(s32 area, s32 arg1);
void Level_InitScripts(s32 area);
void func_800376F0(s32 area);
void Farm_InitScripts(void);
void AresLair_InitScripts(void);
void AstrLair_InitScripts(void);
void func_80037CFC(Object *obj);
void GrypLair_InitScripts(void);
void func_800381EC(Object *obj);
void func_800382BC(Object *obj);
void func_80038308(Object *obj);
void func_8003843C(s32 area);
void Traycus_InitScripts(void);
void Forest_InitScripts(void);
void Cave_InitScripts(void);
void Thrace_InitScripts(void);
void Chasm_InitScripts(void);
void MnemLair_InitScripts(void);
void func_800389E8(Object *obj);
void Seapath_InitScripts(void);
void Porticus_InitScripts(void);
void Forge_InitScripts(void);
void Gos_InitScripts(void);
void func_80038AE0(Object *obj);
void func_80038BC8(Object *obj);
void Olympus_InitScripts(void);
void func_80039528(Object *obj);
void func_800397A4(Object *obj);
void func_80039BCC(Object *obj);
void func_80039D50(Object *obj);
void func_80039E30(Object *obj);
void func_80039F28(Object *obj);
void func_80039FD4(Object *obj);
void func_8003A194(Object *obj);
void func_8003A2D8(Object *obj);
void ForestGate_Update(Object *obj);
void FrontEnd_Update(Object *obj);
void FrontEnd_Draw(Object *obj);
void FrontEnd_LogoUpdate(Object *obj);
void FrontEnd_PressStartUpdate(Object *obj);
void FrontEnd_MenuUpdate(Object *obj);
void FrontEnd_LanguageMenuUpdate(Object *obj);
void FrontEnd_Init(void);
void Demo_Update(void);
void StoryPicture_Init(s32 story);
void StoryPicture_Update(Object *obj);
void StoryPicture_Draw(Object *obj);
void Credits_Draw(s32 count, u8 *color);
void Story_Command(s32 cmd);
void func_8003D4CC(void);
void func_8003D5F8(Object *obj, s32 slot);

#endif
