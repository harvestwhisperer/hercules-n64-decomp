#ifndef SRC_GAME_CORE_AUDIO_H
#define SRC_GAME_CORE_AUDIO_H

#include "ultra64.h"
#include "lib/libmus/src/libmus.h"
#include "types/object.h"

/* Audio thread over libmus: other threads post commands (Audio_SendCmd), the thread runs them. */

/* Audio_SendCmd commands, named by the libmus call each makes (research/decomp/audio.md). */
#define AUDIO_CMD_MUSIC_VOLUME      0  /* MusSetMasterVolume(MUSFLAG_SONGS, arg) */
#define AUDIO_CMD_SFX_VOLUME        1  /* MusSetMasterVolume(MUSFLAG_EFFECTS, arg) */
#define AUDIO_CMD_MASTER_VOLUME     2  /* both */
#define AUDIO_CMD_PLAY_SONG         3  /* song arg (restarted if it is loaded and has ended) */
#define AUDIO_CMD_STOP_SONG         4
#define AUDIO_CMD_PLAY_SFX0         5  /* effect arg of bank 0 */
#define AUDIO_CMD_PLAY_SFX          6  /* effect arg of the selected bank, next volume/pan/reverb */
#define AUDIO_CMD_PLAY_SFX0_VOL     7  /* effect arg of bank 0 at gSfxVolumes0[arg], next pan */
#define AUDIO_CMD_START_HELD_SFX0   8  /* effect arg of bank 0, its handle kept in sSfxHandle */
#define AUDIO_CMD_STOP_HELD_SFX0    9  /* stops sSfxHandle */
#define AUDIO_CMD_NEXT_SFX_VOLUME   10 /* volume, pan, reverb of the next AUDIO_CMD_PLAY_SFX */
#define AUDIO_CMD_NEXT_SFX_PAN      11
#define AUDIO_CMD_NEXT_SFX_REVERB   12
#define AUDIO_CMD_SONG_TEMPO        13
#define AUDIO_CMD_SONG_VOLUME       14
#define AUDIO_CMD_SONG_PAN          15
#define AUDIO_CMD_NOP_16            16
#define AUDIO_CMD_EMITTER_PLAY      17 /* sound emitter object arg: start, repeat or update */
#define AUDIO_CMD_EMITTER_UPDATE    18 /* sound emitter object arg: volume, pan, reverb, pitch */
#define AUDIO_CMD_MARKER_CALLBACK   19 /* MusSetMarkerCallback(arg) */
#define AUDIO_CMD_SFX_BANK          20 /* select effect bank arg (0..2) */
#define AUDIO_CMD_NOP_21            21
#define AUDIO_CMD_NOP_22            22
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
