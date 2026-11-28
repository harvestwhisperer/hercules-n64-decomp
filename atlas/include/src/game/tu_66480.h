#ifndef SRC_GAME_TU_66480_H
#define SRC_GAME_TU_66480_H

#include "ultra64.h"
#include "types/object.h"
#include "types/unknown.h"

/* Event triggers. */
extern s32 gTriggerCount;                /* triggers in use */
extern Trigger gTriggers[25];

/* Level state, cleared by func_80065E6C. */
extern s32 D_801517C8;
extern s32 D_801517CC;
extern s32 D_801517D0;
extern s32 D_801517D8;
extern s32 D_801517EC;
extern s32 D_801517F0;
extern s32 D_801517F4;
extern s32 D_801517F8;
extern s32 D_801517FC;
extern s32 D_80151828;
extern s32 D_80151830;
extern s32 D_80151834;
extern s32 D_80151838;
extern s32 D_8015183C;
extern s32 D_80151858;
extern s32 D_8015185C;
extern s32 D_80151860;
extern s32 D_80151E58;
extern s32 D_80151E5C;
extern s32 D_80151E60;
extern s32 D_80151E6C;
extern s32 D_80151E7C;
extern s32 D_80151E80;
extern s32 D_80151E84;
extern s32 D_80151E88;
extern s32 D_80151E8C;
extern s32 D_80151E90;
extern s32 D_801517C4;           /* gTriggers index */
extern s32 D_80151E94;
extern s32 D_80151E98;
extern s32 D_80151E9C;
extern s32 D_80151EA0;
extern s32 D_80151EA8;
extern s32 D_80151EAC;
extern s32 D_80151EB0;
extern s32 D_80151EB4;
extern s32 D_80151EC4;           /* gTriggers index */
extern s32 D_80151ECC;           /* gTriggers index (set by Farm_InitScripts) */
extern s32 D_80151ED0;
extern s32 D_80151ED4;
extern s32 D_80151ED8;
extern s32 D_80151EDC;
extern s32 D_80151EEC;
extern Object *D_80151EF0;
extern s32 D_80151EF4;
extern Object *D_80151EF8;
extern Object *D_80151EFC;
extern s32 D_80151F08;
extern s32 D_80151F18;
extern s32 D_80151F1C;
extern s32 D_80151F20;
extern s32 D_80151F24;
extern s32 D_80151F28;
extern s32 D_80151F30;

void Trigger_Update(s32 kind);
s32 Trigger_Add(Object *obj, s32 kind, s32 repeat, s32 range, s32 arg4, char *dialog,
                  void (*callback)(Object *obj));
void func_80065E6C(void);

#endif
