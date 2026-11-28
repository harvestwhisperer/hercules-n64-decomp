#ifndef SRC_GAME_CORE_AUDIO_H
#define SRC_GAME_CORE_AUDIO_H

#include "ultra64.h"
#include "lib/libmus/src/libmus.h"
#include "types/object.h"

/* Audio thread over libmus: other threads post commands (Audio_SendCmd), the thread runs them. */
void Audio_Init(void);
void Audio_SendCmd(s32 cmd, s32 arg);
void Audio_ThreadMain(void *arg);
void Audio_PlaySfxAt(s32 fx, s32 bank, f32 range, f32 *pos, s32 reverb);
void SoundEmitter_Remove(Object *obj);
void SoundEmitter_Update(Object *obj);
Object *SoundEmitter_Create(s32 fx, s32 bank, s32 range);
void Audio_PlayAreaSong(s32 area);
void PiDmaRead(u32 devAddr, void *dramAddr, s32 size, s32 pri);
void Audio_LoadSong(s32 song, void *dst);
void Audio_InitMusic(void);
void Audio_LoadFxBanks(void);
void Audio_SchedInstall(void);
void Audio_SchedWaitFrame(void);
void Audio_SchedDoTask(musTask *task);
void Audio_FadeOut(s32 frames);
void Audio_SetMusicFade(s32 step);
void Audio_UpdateMusicFade(void);
void Audio_SetSfxFade(s32 step);
void Audio_UpdateSfxFade(void);
void Audio_MuteSfxNow(void);
void Audio_RestoreSfxVolumeNow(void);
void Audio_StopSongNow(void);
s32 Audio_GetSfxVolume(s32 bank, s32 fx);
void Audio_SetSfxVolume(s32 bank, s32 fx, s32 volume);

#endif
