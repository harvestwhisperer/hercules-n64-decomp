#ifndef SRC_GAME_CORE_CONT_H
#define SRC_GAME_CORE_CONT_H

#include "ultra64.h"

/* Controller ports (MAXCONTROLLERS = 4). */
#define CONTROLLER_1 0
#define CONTROLLER_2 1
#define CONTROLLER_3 2
#define CONTROLLER_4 3

/* Controller 0 input, updated by Cont_Read once per frame. */
extern s32 gContHeld[4];          /* buttons held */
extern s32 gContPressed[4];       /* buttons pressed this frame ([0]: controller 0) */
extern s32 gContStickX[4];       /* stick x ([0]: controller 0) */
extern s32 gContStickY[4];       /* stick y ([0]: controller 0) */

/* Controller Pak of port 0: osPfsFileState result and state of each of the 16 notes. */
extern s32 gPakNoteErr[16];
extern OSPfsState gPakNotes[16];

extern s32 gRumbleMotorOn[MAXCONTROLLERS]; /* per controller: rumble motor running */

void SiLock_Init(void);
void SiLock_Take(void);
void SiLock_Release(void);
void Rumble_MotorThread(void *arg);
void Rumble_MotorOn(s32 port);
void Rumble_MotorOff(s32 port);
void Rumble_StopNow(s32 port);
u8 Cont_Read(s32 port);
void Cont_Init(void);
s32 Pak_Identify(void);
s32 Pak_GetFilesUsed(s32 init);
s32 Cont_IsConnected(s32 port);
s32 Pak_IsPlugged(s32 port);
s32 Rumble_IsPresent(s32 port);
s32 Pak_PollPlugged(s32 port);
s32 Rumble_Probe(s32 port);
void Pak_ClearPlugged(s32 port);
s32 Rumble_MotorInit(s32 port);
s32 Pak_Check(s32 port);
s32 Pak_Repair(s32 port);
void Pak_Lock(void);
void Pak_Unlock(void);
s32 Pak_WriteFile(char *name, void *buf, s32 size, s32 slot);
s32 Pak_DeleteNote(s32 fileNo);
s32 Pak_ReadFile(char *name, void *buf, s32 size);
s32 Pak_FindSaveFile(void);
s32 Pak_Scan(s32 init);
char *Pak_EncodeName(char *src);
char *Pak_DecodeName(u8 *src, s32 len);
s32 Pak_GetFreeBytes(void);
s32 Mempak_CheckPak(void);
s32 Mempak_SaveCheckpoint(void);
s32 Mempak_CheckSave(void);
s32 Mempak_CheckRumble(void);
s32 Mempak_Repair(void);
s32 Mempak_ClearDamaged(void);
s32 Mempak_ClearFlags(void);
s32 Mempak_KillPak(s32 cmd);
s32 Rumble_Reinit(s32 port);

#endif
