#include "common.h"
#include "PR/ucode.h"
#include "ultra64.h"
#include "lib/libmus/src/libmus.h"
#include "types/audio.h"
#include "types/sched.h"

static s32 D_80103A70;
static s32 sSfxNextVolume; /* volume of the next AUDIO_CMD_PLAY_SFX effect */
static s32 sSfxNextPan; /* pan of the next AUDIO_CMD_PLAY_SFX(0_VOL) effect */
static musHandle sSfxHandle; /* effect started by AUDIO_CMD_START_HELD_SFX0 */
static musHandle gSongHandle; /* playing song */
static s32 gCurSong; /* loaded song, -1 = none */
static s32 gSongTempo; /* song tempo */
static OSThread gAudioThread; /* audio thread, followed by its 0x800-byte stack */
static s32 sAudioStack[512];
static ThreadCmd gAudioCmdRing[16]; /* command ring; its address is the stack top */
static s32 sAudioCmdNext; /* next command slot */
static s32 D_801044C4;
static s32 D_801044C8;
static ScClient sAudioSchedClient;
static s32 D_801044D8[2];
static OSMesgQueue sAudioRetraceQueue; /* scheduler messages */
static s32 D_801044F8[2];
static OSMesgQueue sAudioTaskDoneQueue; /* audio task done */
static s32 D_80104518[2];
static OSMesg sAudioRetraceMesgBuf[4];
static OSMesg sAudioTaskDoneMesgBuf[4];
static u8 sSfxBank0[4048]; /* effect bank 0 (bank2_tbl) */
static u8 sSfxBank1[4200]; /* effect bank 1 (bank3_tbl) */
static u8 sSfxBank2[2704]; /* effect bank 2 (bank4_tbl) */
static u8 sSfxPtrBank0[25800]; /* bank2 pointer table */
static u8 sSfxPtrBank1[25304]; /* bank3 pointer table */
static u8 sSfxPtrBank2[16000]; /* bank4 pointer table */
static u8 gSongBuffer[18600]; /* loaded song */
static u8 gAudioHeap[131104]; /* libmus heap */
static OSMesgQueue gAudioCmdQueue; /* commands for the audio thread */
static u8 gMusicPtrBank[38000]; /* bank1 (music) pointer table */
static OSMesg sAudioCmdMesgBuf[16];
static s32 D_801453B8[3];

#include "src/game/core/audio.h"
#include "types/audio.h"
#include "src/game/core/sched.h"
#include "src/game/world/game.h"
#include "src/game/world/object.h"
#include "src/game/core/main.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"

/* Audio banks in the ROM (splat segment symbols). */
extern u8 audio_bank1_ptr_ROM_START[];
extern u8 audio_bank1_ptr_ROM_END[];
extern u8 audio_bank1_wave_ROM_START[];
extern u8 audio_bank2_ptr_ROM_START[];
extern u8 audio_bank2_ptr_ROM_END[];
extern u8 audio_bank2_wave_ROM_START[];
extern u8 audio_bank2_tbl_ROM_START[];
extern u8 audio_bank2_tbl_ROM_END[];
extern u8 audio_bank3_ptr_ROM_START[];
extern u8 audio_bank3_ptr_ROM_END[];
extern u8 audio_bank3_wave_ROM_START[];
extern u8 audio_bank3_tbl_ROM_START[];
extern u8 audio_bank3_tbl_ROM_END[];
extern u8 audio_bank4_ptr_ROM_START[];
extern u8 audio_bank4_ptr_ROM_END[];
extern u8 audio_bank4_wave_ROM_START[];
extern u8 audio_bank4_tbl_ROM_START[];
extern u8 audio_bank4_tbl_ROM_END[];

/* Effect volumes, one table per effect bank (146, 149 and 94 effects). */
s32 gSfxVolumes0[146] = {
     72,  72,  72,  72,  72,  72,  72,  72,  72,  72,  96,  96,
     72,  72, 225, 126, 108,  96,  96,  96, 144, 225,  96,  96,
     96,  96,  96,  96,  96,  96,  96,  96,  96,  96,  96,  96,
    144, 144, 144, 144, 192, 192, 192, 225, 225, 144, 144,  72,
    112, 112, 112,  72, 126, 126, 192, 192, 192, 192, 255, 255,
    192,  90,  90,  90,  90,  90,  90, 108, 108, 108, 192,  90,
     90,  90,  90,  90,  90, 108, 108,  74,  74, 192,  96,  96,
     96,  96,  96,  96,  96,  78,  78, 192, 192, 192, 144, 192,
    192, 192, 192, 192, 192, 144, 192,  96,  96,  96,  96,  96,
     96,  96,  96,  78,  78, 192, 192, 192, 165, 165,  48,  48,
    165, 225, 144, 192, 192, 192, 126, 126, 126, 255, 255, 108,
    108, 144, 192, 192, 150, 150, 192, 192, 144, 144, 144, 144,
    192, 192,
};
s32 gSfxVolumes1[149] = {
    108, 108, 108, 108, 144, 192, 192, 108, 108, 108,  96, 108,
     96,  96,  96,  96, 108, 108, 192, 192, 192, 192, 192, 192,
    192, 192, 192, 192, 192,  96, 192, 108, 108, 114,  96,  96,
     72,  72, 108, 108, 144, 108, 108, 108, 108,  72,  84,  84,
     84,  96,  96,  96,  96,  96,  96,  84,  84, 108, 108, 144,
    108, 108, 108, 108,  72,  72,  72,  72, 108, 108, 144, 108,
    108, 108,  72,  96,  96,  96, 144, 144, 108, 108, 108, 108,
    108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 192, 192,
    192, 126, 126, 126, 108, 108, 192, 192, 108, 108, 108, 144,
    144, 108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 168,
    144,  84,  84,  96,  96,  96, 255, 255, 255, 255, 150, 150,
    150, 196,  96,  48, 192, 192, 192,  90,  90, 192, 192, 192,
    192, 144, 144, 165, 165,
};
s32 gSfxVolumes2[94] = {
    108, 108, 108, 255, 108, 108, 108, 108, 108, 108, 108, 192,
    192, 192, 192, 192, 192, 144, 144, 144, 255, 192, 144, 192,
    192, 192, 108, 108, 108, 192,  56,  56,  56,  56,  56, 108,
    108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 108,
    108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 144, 192,
    192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 126,
    126, 144, 144, 108, 108, 108, 108, 108, 126, 126, 126, 126,
    126, 144, 144, 126, 126, 126, 126, 126, 160, 108,
};

/* Songs in the ROM (splat segment symbols). */
extern u8 audio_seq_00_ROM_START[], audio_seq_00_ROM_END[];
extern u8 audio_seq_01_ROM_START[], audio_seq_01_ROM_END[];
extern u8 audio_seq_02_ROM_START[], audio_seq_02_ROM_END[];
extern u8 audio_seq_03_ROM_START[], audio_seq_03_ROM_END[];
extern u8 audio_seq_04_ROM_START[], audio_seq_04_ROM_END[];
extern u8 audio_seq_05_ROM_START[], audio_seq_05_ROM_END[];
extern u8 audio_seq_06_ROM_START[], audio_seq_06_ROM_END[];
extern u8 audio_seq_07_ROM_START[], audio_seq_07_ROM_END[];
extern u8 audio_seq_08_ROM_START[], audio_seq_08_ROM_END[];
extern u8 audio_seq_09_ROM_START[], audio_seq_09_ROM_END[];
extern u8 audio_seq_10_ROM_START[], audio_seq_10_ROM_END[];
extern u8 audio_seq_11_ROM_START[], audio_seq_11_ROM_END[];
extern u8 audio_seq_12_ROM_START[], audio_seq_12_ROM_END[];
extern u8 audio_seq_13_ROM_START[], audio_seq_13_ROM_END[];
extern u8 audio_seq_14_ROM_START[], audio_seq_14_ROM_END[];
extern u8 audio_seq_15_ROM_START[], audio_seq_15_ROM_END[];
extern u8 audio_seq_16_ROM_START[], audio_seq_16_ROM_END[];
extern u8 audio_seq_17_ROM_START[], audio_seq_17_ROM_END[];

#define SONG(n) { CART(audio_seq_##n##_ROM_START), CART(audio_seq_##n##_ROM_END), 0 }

/* Songs: cart range; size is filled in by Audio_InitMusic. */
SongEntry gSongTable[SONG_COUNT] = {
    SONG(00), SONG(01), SONG(02),
    SONG(03), SONG(04), SONG(05),
    SONG(06), SONG(07), SONG(08),
    SONG(09), SONG(10), SONG(11),
    SONG(12), SONG(13), SONG(14),
    SONG(15), SONG(16), SONG(17),
};

/* libmus scheduler callbacks */
musSched gMusSchedCallbacks = { Audio_SchedInstall, Audio_SchedWaitFrame, Audio_SchedDoTask };

static s32 sSfxNextReverb = 0; /* reverb of the next AUDIO_CMD_PLAY_SFX effect */

extern s32 gMusicFadeStep; /* music volume change per frame */
extern s32 gSfxVolume; /* effects volume */
extern s32 gSfxFadeStep; /* effects volume change per frame */

/* Starts the audio thread and its command queue. */
void Audio_Init(void) {
    D_801044C4 = 0;
    sAudioCmdNext = 0;
    osCreateMesgQueue(&gAudioCmdQueue, sAudioCmdMesgBuf, 16);
    osCreateThread(&gAudioThread, 4, Audio_ThreadMain, NULL, gAudioCmdRing, 15);
    osStartThread(&gAudioThread);
}

/* Posts a command to the audio thread. */
void Audio_SendCmd(s32 cmd, s32 arg) {
    gAudioCmdRing[sAudioCmdNext].arg = arg;
    gAudioCmdRing[sAudioCmdNext].cmd = cmd;
    osSendMesg(&gAudioCmdQueue, &gAudioCmdRing[sAudioCmdNext], OS_MESG_BLOCK);
    sAudioCmdNext++;
    if (sAudioCmdNext == 16) {
        sAudioCmdNext = 0;
    }
}

/* Audio thread: initialises libmus and the banks, then runs posted commands. */
void Audio_ThreadMain(void *arg) {
    ThreadCmd *msg;
    Object *obj;
    s32 cmd;
    s32 val;

    Audio_InitMusic();
    Audio_LoadFxBanks();
    gCurSong = -1;
    gSongHandle = 0;
    D_801044C8 = 0;
    gSongTempo = 128;
    while (TRUE) {
        osRecvMesg(&gAudioCmdQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        cmd = msg->cmd;
        val = msg->arg;
        switch (cmd) {
            case AUDIO_CMD_MUSIC_VOLUME:
                MusSetMasterVolume(MUSFLAG_SONGS, val);
                break;
            case AUDIO_CMD_SFX_VOLUME:
                MusSetMasterVolume(MUSFLAG_EFFECTS, val);
                break;
            case AUDIO_CMD_MASTER_VOLUME:
                MusSetMasterVolume(MUSFLAG_SONGS | MUSFLAG_EFFECTS, val);
                break;
            case AUDIO_CMD_PLAY_SONG: /* play a song (restart it if it is the loaded one and has ended) */
                if (val == gCurSong) {
                    if (gSongHandle != 0) {
                        break;
                    }
                    gSongHandle = MusStartSong(gSongBuffer);
                    MusHandleSetTempo(gSongHandle, gSongTempo);
                } else {
                    if (gSongHandle != 0) {
                        MusHandleStop(gSongHandle, 0);
                        gSongHandle = 0;
                    }
                    Audio_LoadSong(val, gSongBuffer);
                    gCurSong = val;
                    gSongHandle = MusStartSong(gSongBuffer);
                    MusHandleSetTempo(gSongHandle, gSongTempo);
                }
                break;
            case AUDIO_CMD_STOP_SONG: /* stop the song */
                if (gSongHandle != 0) {
                    MusHandleStop(gSongHandle, 0);
                    gSongHandle = 0;
                    gCurSong = -1;
                    gSongTempo = 128;
                }
                break;
            case AUDIO_CMD_PLAY_SFX0:
                MusFxBankSetSingle(sSfxBank0);
                MusStartEffect(val);
                break;
            case AUDIO_CMD_PLAY_SFX: /* effect of the current bank with the next volume, pan and reverb */
                MusHandleSetReverb(MusStartEffect2(val, sSfxNextVolume, sSfxNextPan, 0, -1), sSfxNextReverb);
                sSfxNextReverb = 0;
                break;
            case AUDIO_CMD_PLAY_SFX0_VOL:
                MusFxBankSetSingle(sSfxBank0);
                MusHandleSetReverb(MusStartEffect2(val, gSfxVolumes0[val], sSfxNextPan, 0, -1),
                                   sSfxNextReverb);
                sSfxNextReverb = 0;
                break;
            case AUDIO_CMD_START_HELD_SFX0:
                MusFxBankSetSingle(sSfxBank0);
                sSfxHandle = MusStartEffect(val);
                break;
            case AUDIO_CMD_STOP_HELD_SFX0:
                if (sSfxHandle != 0) {
                    MusHandleStop(sSfxHandle, 0);
                }
                break;
            case AUDIO_CMD_NEXT_SFX_VOLUME:
                sSfxNextVolume = val;
                break;
            case AUDIO_CMD_NEXT_SFX_PAN:
                sSfxNextPan = val;
                break;
            case AUDIO_CMD_NEXT_SFX_REVERB:
                sSfxNextReverb = val;
                break;
            case AUDIO_CMD_SONG_TEMPO:
                gSongTempo = val;
                if (gSongHandle != 0) {
                    MusHandleSetTempo(gSongHandle, val);
                }
                break;
            case AUDIO_CMD_SONG_VOLUME:
                if (gSongHandle != 0) {
                    MusHandleSetVolume(gSongHandle, val);
                }
                break;
            case AUDIO_CMD_SONG_PAN:
                if (gSongHandle != 0) {
                    MusHandleSetPan(gSongHandle, val);
                }
                break;
            case AUDIO_CMD_EMITTER_PLAY: { /* start, repeat or update a sound emitter's effect */
                s32 extra;
                s32 unused[2]; /* never used; occupies 8 bytes of the stack frame */

                obj = (Object *)val;
                if (obj->vars.soundEmitter.playFx == -1) {
                    if (obj->vars.soundEmitter.handle != 0) {
                        MusHandleStop(obj->vars.soundEmitter.handle, 0);
                        obj->vars.soundEmitter.handle = 0;
                    }
                    break;
                }
                if (obj->vars.soundEmitter.handle == 0) {
                    if (obj->vars.soundEmitter.repeatDelay == 0) {
                        if (obj->vars.soundEmitter.bank == 0) {
                            MusFxBankSetSingle(sSfxBank0);
                        } else if (obj->vars.soundEmitter.bank == 1) {
                            MusFxBankSetSingle(sSfxBank1);
                        } else {
                            MusFxBankSetSingle(sSfxBank2);
                        }
                        obj->vars.soundEmitter.handle = MusStartEffect2(obj->vars.soundEmitter.playFx, obj->vars.soundEmitter.volume, obj->vars.soundEmitter.pan, 0, -1);
                        goto set_reverb;
                    }
                } else if (MusHandleAsk(obj->vars.soundEmitter.handle)) {
                    MusHandleSetVolume(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.volume);
                    MusHandleSetPan(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.pan);
                    goto set_reverb;
                }
                if (Obj_TickTimer(obj)) {
                    if (obj->vars.soundEmitter.bank == 0) {
                        MusFxBankSetSingle(sSfxBank0);
                    } else if (obj->vars.soundEmitter.bank == 1) {
                        MusFxBankSetSingle(sSfxBank1);
                    } else {
                        MusFxBankSetSingle(sSfxBank2);
                    }
                    obj->vars.soundEmitter.handle = MusStartEffect2(obj->vars.soundEmitter.playFx, obj->vars.soundEmitter.volume, obj->vars.soundEmitter.pan, 0, -1);
                    extra = 0;
                    if (obj->vars.soundEmitter.randomRepeat != 0 || obj->vars.soundEmitter.randomRange != 0) {
                        extra = guRandom() % obj->vars.soundEmitter.randomRange + 1;
                    }
                    if (obj->vars.soundEmitter.repeatDelay != 0) {
                        obj->timer = (obj->vars.soundEmitter.repeatDelay + extra) * 100;
                    } else {
                        obj->timer = 0;
                    }
                }
                goto set_reverb;
            }
            case AUDIO_CMD_EMITTER_UPDATE: /* update a sound emitter's effect */
                obj = (Object *)val;
                if (obj->vars.soundEmitter.playFx != -1) {
                    if (obj->vars.soundEmitter.handle == 0) {
                        obj->vars.soundEmitter.handle = 0;
                        MusHandleSetVolume(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.volume);
                        MusHandleSetPan(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.pan);
                        goto set_reverb;
                    } else {
                        sSfxHandle = MusHandleAsk(obj->vars.soundEmitter.handle);
                        if (sSfxHandle != 0) {
                            MusHandleSetVolume(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.volume);
                            MusHandleSetPan(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.pan);
                        } else {
                            obj->vars.soundEmitter.handle = 0;
                        }
                    }
                set_reverb:
                    MusHandleSetReverb(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.reverb);
                    MusHandleSetFreqOffset(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.freqOffset / 10);
                } else if (obj->vars.soundEmitter.handle != 0) {
                    MusHandleStop(obj->vars.soundEmitter.handle, 0);
                    obj->vars.soundEmitter.handle = 0;
                }
                break;
            case AUDIO_CMD_MARKER_CALLBACK:
                MusSetMarkerCallback((void *)val);
                break;
            case AUDIO_CMD_SFX_BANK: /* select the effect bank */
                if (val == 0) {
                    MusFxBankSetSingle(sSfxBank0);
                } else if (val == 1) {
                    MusFxBankSetSingle(sSfxBank1);
                } else {
                    MusFxBankSetSingle(sSfxBank2);
                }
                break;
            case AUDIO_CMD_NOP_21:
            case AUDIO_CMD_NOP_22:
                break;
        }
    }
}

/* Plays effect fx of a bank at pos: volume and reverb fall off with the distance from gSfxListener,
 * pan follows the direction; silent beyond range. range <= 0: full volume, centred. */
void Audio_PlaySfxAt(s32 fx, s32 bank, f32 range, f32 *pos, s32 reverb) {
    f32 dx, dy, dz;
    f32 dist = 0.0f;
    f32 scale;
    s32 angle;
    s32 pan;
    s32 volume;
    s32 base;

    if (range > 0.0f) {
        dx = gSfxListener->worldPos[0] - pos[0];
        dz = gSfxListener->worldPos[2] - pos[2];
        dy = gSfxListener->worldPos[1] - pos[1];
        angle = atan2s(dx, dz);
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        pan = 128 - MulSin(128, gSfxListenerAngles[2] - angle);
        if (pan < 0) {
            pan = 0;
        }
        if (pan > 256) {
            pan = 256;
        }
    } else {
        pan = 128;
    }
    if ((dist == 0.0f) | (dist < range)) {
        if (dist == 0.0f) {
            scale = 1.0f;
            if (bank == 0) {
                volume = gSfxVolumes0[fx];
            } else if (bank == 1) {
                volume = gSfxVolumes1[fx];
            } else {
                volume = gSfxVolumes2[fx];
            }
        } else {
            dist -= 500.0f;
            scale = (range - dist) / range;
            if (bank == 0) {
                base = gSfxVolumes0[fx];
            } else if (bank == 1) {
                base = gSfxVolumes1[fx];
            } else {
                base = gSfxVolumes2[fx];
            }
            volume = base * scale;
        }
        if (reverb != 0) {
            Audio_SendCmd(AUDIO_CMD_NEXT_SFX_REVERB, reverb * scale);
        }
        Audio_SendCmd(AUDIO_CMD_NEXT_SFX_VOLUME, volume);
        Audio_SendCmd(AUDIO_CMD_NEXT_SFX_PAN, pan);
        Audio_SendCmd(AUDIO_CMD_SFX_BANK, bank);
        Audio_SendCmd(AUDIO_CMD_PLAY_SFX, fx);
    }
}

/* Removal callback of a sound emitter: stops its effect and frees the object. */
void SoundEmitter_Remove(Object *obj) {
    obj->vars.soundEmitter.playFx = -1;
    Audio_SendCmd(AUDIO_CMD_EMITTER_PLAY, (s32)obj);
    Obj_Free(obj);
}

/* Per-frame callback of a sound emitter: while gSfxListener is in range, (re)plays its effect with
 * volume, pan and reverb by distance; on leaving the range, stops it and sets the repeat delay. */
void SoundEmitter_Update(Object *obj) {
    f32 dx, dy, dz;
    f32 dist;
    f32 scale;
    s32 angle;
    s32 pan;
    s32 volume;
    s32 base;
    s32 extra;
    s32 unused[2]; /* never used; occupies 8 bytes of the stack frame */

    if (obj->vars.soundEmitter.enabled == 0) {
        goto stop;
    }
    if (obj->vars.soundEmitter.startDelay != 0) {
        obj->vars.soundEmitter.startDelay -= gDeltaTicks;
        if (obj->vars.soundEmitter.startDelay > 0) {
            return;
        }
        obj->vars.soundEmitter.startDelay = 0;
    }
    dist = 0.0f;
    pan = 128;
    if (obj->vars.soundEmitter.range != 0) {
        dx = gSfxListener->worldPos[0] - obj->worldPos[0];
        dz = gSfxListener->worldPos[2] - obj->worldPos[2];
        dy = gSfxListener->worldPos[1] - obj->worldPos[1];
        angle = atan2s(dx, dz);
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        pan = MulSin(128, gSfxListenerAngles[2] - angle) + 128;
        if (pan < 0) {
            pan = 0;
        }
        if (pan > 256) {
            pan = 256;
        }
    }
    if (obj->vars.soundEmitter.range >= (s32)dist) {
        obj->vars.soundEmitter.inRange = TRUE;
        if (dist == 0.0f) {
            scale = 1.0f;
            if (obj->vars.soundEmitter.bank == 0) {
                volume = gSfxVolumes0[obj->vars.soundEmitter.fx];
            } else if (obj->vars.soundEmitter.bank == 1) {
                volume = gSfxVolumes1[obj->vars.soundEmitter.fx];
            } else {
                volume = gSfxVolumes2[obj->vars.soundEmitter.fx];
            }
        } else {
            dist -= 500.0f;
            scale = (obj->vars.soundEmitter.range - dist) / obj->vars.soundEmitter.range;
            /* bank 1 takes its volume from bank 2's table here */
            if (obj->vars.soundEmitter.bank == 0) {
                base = gSfxVolumes0[obj->vars.soundEmitter.fx];
            } else {
                base = gSfxVolumes2[obj->vars.soundEmitter.fx];
            }
            volume = base * scale;
        }
        if (obj->vars.soundEmitter.reverbMax <= 128) {
            obj->vars.soundEmitter.reverb = obj->vars.soundEmitter.reverbMax * scale;
        } else {
            obj->vars.soundEmitter.reverb = 0;
        }
        obj->vars.soundEmitter.freqOffset = 0;
        obj->vars.soundEmitter.pan = pan;
        obj->vars.soundEmitter.volume = volume;
        obj->vars.soundEmitter.playFx = obj->vars.soundEmitter.fx;
        Audio_SendCmd(AUDIO_CMD_EMITTER_PLAY, (s32)obj);
        return;
    }
    if (!obj->vars.soundEmitter.inRange) {
        return;
    }
    extra = 0;
    if (obj->vars.soundEmitter.randomRepeat != 0 || obj->vars.soundEmitter.randomRange != 0) {
        extra = guRandom() % obj->vars.soundEmitter.randomRange + 1;
    }
    if (obj->vars.soundEmitter.repeatDelay != 0) {
        obj->timer = (obj->vars.soundEmitter.repeatDelay + extra) * 100;
    } else {
        obj->timer = 0;
    }
stop:
    obj->vars.soundEmitter.playFx = -1;
    Audio_SendCmd(AUDIO_CMD_EMITTER_PLAY, (s32)obj);
    obj->vars.soundEmitter.inRange = FALSE;
}

/* Creates a sound emitter object for effect fx of a bank, heard within range. */
Object *SoundEmitter_Create(s32 fx, s32 bank, s32 range) {
    Object *obj = Obj_Create(OBJ_TYPE_SOUND_EMITTER, 0, 0, 0);

    obj->vars.soundEmitter.enabled = TRUE;
    obj->update = SoundEmitter_Update;
    obj->draw = Obj_NoOp;
    obj->vars.soundEmitter.reverbMax = 0;
    obj->vars.soundEmitter.repeatDelay = 0;
    obj->vars.soundEmitter.fx = fx;
    obj->vars.soundEmitter.range = range;
    obj->vars.soundEmitter.inRange = FALSE;
    obj->vars.soundEmitter.handle = 0;
    obj->vars.soundEmitter.randomRepeat = 0;
    obj->vars.soundEmitter.randomRange = 0;
    obj->vars.soundEmitter.bank = bank;
    obj->destroy = SoundEmitter_Remove;
    return obj;
}

/* Plays the song of an area; areas without one keep the current song. */
void Audio_PlayAreaSong(s32 area) {
    switch (area) {
        case AREA_FARM:
        case AREA_GOS:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_FARM);
            break;
        case AREA_NESPA:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_NESPA);
            break;
        case AREA_TRAYCUS:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_TRAYCUS);
            break;
        case AREA_SMPASS:
        case AREA_LABRINTH:
        case AREA_ASTRMAZE:
        case AREA_GIGAMAZE:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_SMPASS);
            break;
        case AREA_THRACE:
        case AREA_ALPSIUS:
        case AREA_FORGE:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_THRACE);
            break;
        case AREA_RDTHRACE:
        case AREA_SEAPATH:
        case AREA_DEMO3:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_RDTHRACE);
            break;
        case AREA_OLYMPUS:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_OLYMPUS);
            break;
        case AREA_RUINS:
        case AREA_DEMO2:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_RUINS);
            break;
        case AREA_FOREST:
        case AREA_CAVE:
        case AREA_DEMO1:
        case AREA_DEMO4:
        case AREA_DEMO5:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_FOREST);
            break;
        case AREA_PORTICUS:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_PORTICUS);
            break;
        case AREA_ARESLAIR:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_ARESLAIR);
            break;
        case AREA_BRAXLAIR:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_8);
            break;
        case AREA_ROOM1:
        case AREA_ROOM2:
        case AREA_ROOM3:
        case AREA_ROOM4:
        case AREA_ROOM5:
        case AREA_ROOM6:
        case AREA_ROOM7:
        case AREA_ROOM8:
        case AREA_ROOM9:
        case AREA_ROOM10:
        case AREA_ROOM11:
        case AREA_ROOM12:
        case AREA_ROOM13:
        case AREA_ROOM14:
        case AREA_ROOM20:
        case AREA_ROOM21:
        case AREA_ROOM22:
        case AREA_ROOM23:
        case AREA_ROOM24:
        case AREA_ROOM25:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_12);
            break;
        case AREA_ROOM15:
        case AREA_ROOM17:
        case AREA_ROOM19:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_2);
            break;
        case AREA_ROOM16:
        case AREA_ROOM18:
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_3);
            break;
    }
}

/* Reads size bytes from the cartridge by PI DMA in 0x2000-byte pieces, waiting for each. */
void PiDmaRead(u32 devAddr, void *dramAddr, s32 size, s32 pri) {
    OSIoMesg mb;
    OSMesg msg;
    s32 len;

    while (size != 0) {
        len = size;
        if (size > 0x2000) {
            len = 0x2000;
        }
        osInvalDCache(dramAddr, len);
        if (pri) {
            osPiStartDma(&mb, OS_MESG_PRI_HIGH, OS_READ, devAddr, dramAddr, len, &gDmaMesgQueue);
        } else {
            osPiStartDma(&mb, OS_MESG_PRI_NORMAL, OS_READ, devAddr, dramAddr, len, &gDmaMesgQueue);
        }
        osRecvMesg(&gDmaMesgQueue, &msg, OS_MESG_BLOCK);
        devAddr += len;
        size -= len;
        dramAddr = (u8 *)dramAddr + len;
    }
}

/* Loads a song into dst. */
void Audio_LoadSong(s32 song, void *dst) {
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(gSongTable[song].start, dst, gSongTable[song].size, 1);
    while (osPiGetStatus() != 0) {
    }
}

/* Sizes the songs, loads bank1's pointer table and initialises libmus with bank1 as the
 * instrument bank. */
void Audio_InitMusic(void) {
    musConfig config;
    s32 i;

    for (i = 0; i < SONG_COUNT; i++) {
        gSongTable[i].size = gSongTable[i].end - gSongTable[i].start;
    }
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank1_ptr_ROM_START), gMusicPtrBank,
              CART(audio_bank1_ptr_ROM_END) - CART(audio_bank1_ptr_ROM_START), 1);
    config.control_flag = 0;
    config.channels = 24;
    config.sched = &gSched;
    config.thread_priority = 119;
    config.heap = gAudioHeap;
    config.heap_length = 0x20020;
    config.ptr = gMusicPtrBank;
    config.default_fxbank = NULL;
    config.fifo_length = 128;
    config.wbk = (u8 *)CART(audio_bank1_wave_ROM_START);
    config.syn_output_rate = 22050;
    config.syn_updates = 512;
    config.syn_rsp_cmds = 4096;
    config.syn_retraceCount = 1;
    config.syn_num_dma_bufs = 96;
    config.syn_dma_buf_size = 0x100;
    MusSetScheduler(&gMusSchedCallbacks);
    MusInitialize(&config);
}

/* Loads the three effect banks (banks 2-4): pointer table and effect table of each. */
void Audio_LoadFxBanks(void) {
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank2_ptr_ROM_START), sSfxPtrBank0,
              CART(audio_bank2_ptr_ROM_END) - CART(audio_bank2_ptr_ROM_START), 1);
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank2_tbl_ROM_START), sSfxBank0,
              CART(audio_bank2_tbl_ROM_END) - CART(audio_bank2_tbl_ROM_START), 1);
    MusPtrBankInitialize(sSfxPtrBank0, (void *)CART(audio_bank2_wave_ROM_START));
    MusFxBankInitialize(sSfxBank0);
    MusFxBankSetPtrBank(sSfxBank0, sSfxPtrBank0);

    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank3_ptr_ROM_START), sSfxPtrBank1,
              CART(audio_bank3_ptr_ROM_END) - CART(audio_bank3_ptr_ROM_START), 1);
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank3_tbl_ROM_START), sSfxBank1,
              CART(audio_bank3_tbl_ROM_END) - CART(audio_bank3_tbl_ROM_START), 1);
    MusPtrBankInitialize(sSfxPtrBank1, (void *)CART(audio_bank3_wave_ROM_START));
    MusFxBankInitialize(sSfxBank1);
    MusFxBankSetPtrBank(sSfxBank1, sSfxPtrBank1);

    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank4_ptr_ROM_START), sSfxPtrBank2,
              CART(audio_bank4_ptr_ROM_END) - CART(audio_bank4_ptr_ROM_START), 1);
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank4_tbl_ROM_START), sSfxBank2,
              CART(audio_bank4_tbl_ROM_END) - CART(audio_bank4_tbl_ROM_START), 1);
    MusPtrBankInitialize(sSfxPtrBank2, (void *)CART(audio_bank4_wave_ROM_START));
    MusFxBankInitialize(sSfxBank2);
    MusFxBankSetPtrBank(sSfxBank2, sSfxPtrBank2);
}

/* libmus scheduler 'install' callback: registers with the game scheduler. */
void Audio_SchedInstall(void) {
    osCreateMesgQueue(&sAudioRetraceQueue, sAudioRetraceMesgBuf, 4);
    osCreateMesgQueue(&sAudioTaskDoneQueue, sAudioTaskDoneMesgBuf, 4);
    scAddClient(&gSched, &sAudioSchedClient, &sAudioRetraceQueue);
}

/* libmus scheduler 'waitframe' callback: waits for a retrace, dropping missed ones. */
void Audio_SchedWaitFrame(void) {
    s16 *msg;

    do {
        osRecvMesg(&sAudioRetraceQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        osRecvMesg(&sAudioRetraceQueue, NULL, OS_MESG_NOBLOCK);
    } while (*msg != SC_CLIENT_RETRACE_MSG);
}

/* libmus scheduler 'dotask' callback: runs the audio task through the game scheduler and waits. */
void Audio_SchedDoTask(musTask *task) {
    ScTask t;
    OSMesg msg;

    t.list.t.data_ptr = task->data;
    t.list.t.data_size = task->data_size;
    t.list.t.ucode = task->ucode;
    t.list.t.ucode_data = task->ucode_data;
    t.next = NULL;
    t.msgQ = &sAudioTaskDoneQueue;
    t.msg = &msg;
    t.list.t.type = M_AUDTASK;
    t.list.t.ucode_boot = (u64 *)rspbootTextStart;
    t.list.t.ucode_boot_size = (s32)rspbootTextEnd - (s32)rspbootTextStart;
    t.list.t.flags = 0;
    t.list.t.ucode_size = SP_UCODE_SIZE;
    t.list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    t.list.t.dram_stack = NULL;
    t.list.t.dram_stack_size = 0;
    t.list.t.output_buff = NULL;
    t.list.t.output_buff_size = NULL;
    t.list.t.yield_data_ptr = NULL;
    t.list.t.yield_data_size = 0;
    osSendMesg(scGetAudioTaskQ(&gSched), &t, OS_MESG_BLOCK);
    osRecvMesg(&sAudioTaskDoneQueue, NULL, OS_MESG_BLOCK);
}

/* Fades music and effects out over frames frames. */
void Audio_FadeOut(s32 frames) {
    s32 step;

    step = gMusicVolume / frames;
    if (step == 0) {
        step = gMusicVolume;
    }
    Audio_SetMusicFade(-step);
    step = gSfxVolume / frames;
    if (step == 0) {
        step = gSfxVolume;
    }
    Audio_SetSfxFade(-step);
}

/* Starts a music volume fade by step per frame (stops the song first if step reaches the ceiling). */
void Audio_SetMusicFade(s32 step) {
    if (step >= gMusicVolumeMax) {
        Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
    }
    gMusicFadeStep = step;
    Audio_UpdateMusicFade();
}

/* Per-frame music fade: ends at the ceiling, or below 16 by stopping the song. */
void Audio_UpdateMusicFade(void) {
    if (gMusicFadeStep != 0) {
        gMusicVolume += gMusicFadeStep;
        if (gMusicVolume >= gMusicVolumeMax) {
            gMusicFadeStep = 0;
            gMusicVolume = gMusicVolumeMax;
        } else if (gMusicVolume < 16) {
            gMusicFadeStep = 0;
            gMusicVolume = 15;
            Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
        }
        Audio_SendCmd(AUDIO_CMD_MUSIC_VOLUME, gMusicVolume);
    }
}

/* Starts an effects volume fade by step per frame (mutes first if step reaches the ceiling). */
void Audio_SetSfxFade(s32 step) {
    if (step >= gSfxVolumeMax) {
        Audio_SendCmd(AUDIO_CMD_SFX_VOLUME, 0);
    }
    gSfxFadeStep = step;
    Audio_UpdateSfxFade();
}

/* Per-frame effects fade: ends at the ceiling, or below 16 after muting. */
void Audio_UpdateSfxFade(void) {
    if (gSfxFadeStep != 0) {
        gSfxVolume += gSfxFadeStep;
        if (gSfxVolume >= gSfxVolumeMax) {
            gSfxFadeStep = 0;
            gSfxVolume = gSfxVolumeMax;
        } else if (gSfxVolume < 16) {
            gSfxFadeStep = 0;
            gSfxVolume = 15;
            Audio_SendCmd(AUDIO_CMD_SFX_VOLUME, 0);
        }
        Audio_SendCmd(AUDIO_CMD_SFX_VOLUME, gSfxVolume);
    }
}

/* Mutes the effects at once (not through the audio thread). */
void Audio_MuteSfxNow(void) {
    MusSetMasterVolume(MUSFLAG_EFFECTS, 0);
}

/* Restores the effects volume to its ceiling at once. */
void Audio_RestoreSfxVolumeNow(void) {
    MusSetMasterVolume(MUSFLAG_EFFECTS, gSfxVolumeMax);
}

/* Stops the song at once (not through the audio thread). */
void Audio_StopSongNow(void) {
    if (gSongHandle != 0) {
        MusHandleStop(gSongHandle, 0);
        gCurSong = -1;
        gSongHandle = 0;
        gSongTempo = 128;
    }
}

/* Returns the volume of effect fx of a bank. */
s32 Audio_GetSfxVolume(s32 bank, s32 fx) {
    switch (bank) {
        case 0:
            return gSfxVolumes0[fx];
        case 1:
            return gSfxVolumes1[fx];
        case 2:
            return gSfxVolumes2[fx];
    }
}

/* Sets the volume of effect fx of a bank. */
void Audio_SetSfxVolume(s32 bank, s32 fx, s32 volume) {
    switch (bank) {
        case 0:
            gSfxVolumes0[fx] = volume;
            break;
        case 1:
            gSfxVolumes1[fx] = volume;
            break;
        case 2:
            gSfxVolumes2[fx] = volume;
            break;
    }
}
