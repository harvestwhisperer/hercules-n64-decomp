#ifndef SRC_GAME_WORLD_LEVEL_H
#define SRC_GAME_WORLD_LEVEL_H

#include "ultra64.h"
#include "types/object.h"
#include "types/actor.h"

extern LevelInfo gLevelTable[64]; /* by area */

void Level_SetupEnvironment(s32 area, s32 arg1);
void Level_InitScripts(s32 area);
void Level_DestroyObjects(s32 area);
void Farm_InitScripts(void);
void AresLair_InitScripts(void);
void AstrLair_InitScripts(void);
void AstrFire_Update(Object *obj);
void GrypLair_InitScripts(void);
void GrypSlider_Update(Object *obj);
void GrypRiser_Update(Object *obj);
void GrypPlatform_Update(Object *obj);
void Rooms_InitScripts(s32 area);
void Traycus_InitScripts(void);
void Forest_InitScripts(void);
void Cave_InitScripts(void);
void Thrace_InitScripts(void);
void Chasm_InitScripts(void);
void MnemLair_InitScripts(void);
void MnemLair_TriggerUpdate(Object *obj);
void Seapath_InitScripts(void);
void Porticus_InitScripts(void);
void Forge_InitScripts(void);
void Gos_InitScripts(void);
void GosWarp_Update(Object *obj);
void GosPedestal_Update(Object *obj);
void Olympus_InitScripts(void);
void OlympusPedestal_Update(Object *obj);
void OlympusKey_Update(Object *obj);
void OlympusKeyWarp_Update(Object *obj);
void OlympusBraxWarp_Update(Object *obj);
void OlympusPedWarp_Update(Object *obj);
void OlympusBlock_Update(Object *obj);
void OlympusBlockWarp_Update(Object *obj);
void Chasm_TriggerUpdate(Object *obj);
void Mill_Update(Object *obj);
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
void SwitchObj_RemovePressed(void);
void Obj_ReplaceModel(Object *obj, s32 slot);

#endif
