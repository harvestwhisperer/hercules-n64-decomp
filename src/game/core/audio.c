#include "common.h"
#include "PR/ucode.h"
#include "lib/libmus/src/player.h"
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

/* Effect volumes, one table per effect bank (0x92, 0x95 and 0x5E effects). */
s32 gSfxVolumes0[146] = {
    0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x60, 0x60,
    0x48, 0x48, 0xE1, 0x7E, 0x6C, 0x60, 0x60, 0x60, 0x90, 0xE1, 0x60, 0x60,
    0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
    0x90, 0x90, 0x90, 0x90, 0xC0, 0xC0, 0xC0, 0xE1, 0xE1, 0x90, 0x90, 0x48,
    0x70, 0x70, 0x70, 0x48, 0x7E, 0x7E, 0xC0, 0xC0, 0xC0, 0xC0, 0xFF, 0xFF,
    0xC0, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x6C, 0x6C, 0x6C, 0xC0, 0x5A,
    0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x6C, 0x6C, 0x4A, 0x4A, 0xC0, 0x60, 0x60,
    0x60, 0x60, 0x60, 0x60, 0x60, 0x4E, 0x4E, 0xC0, 0xC0, 0xC0, 0x90, 0xC0,
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0x90, 0xC0, 0x60, 0x60, 0x60, 0x60, 0x60,
    0x60, 0x60, 0x60, 0x4E, 0x4E, 0xC0, 0xC0, 0xC0, 0xA5, 0xA5, 0x30, 0x30,
    0xA5, 0xE1, 0x90, 0xC0, 0xC0, 0xC0, 0x7E, 0x7E, 0x7E, 0xFF, 0xFF, 0x6C,
    0x6C, 0x90, 0xC0, 0xC0, 0x96, 0x96, 0xC0, 0xC0, 0x90, 0x90, 0x90, 0x90,
    0xC0, 0xC0,
};
s32 gSfxVolumes1[149] = {
    0x6C, 0x6C, 0x6C, 0x6C, 0x90, 0xC0, 0xC0, 0x6C, 0x6C, 0x6C, 0x60, 0x6C,
    0x60, 0x60, 0x60, 0x60, 0x6C, 0x6C, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0,
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0x60, 0xC0, 0x6C, 0x6C, 0x72, 0x60, 0x60,
    0x48, 0x48, 0x6C, 0x6C, 0x90, 0x6C, 0x6C, 0x6C, 0x6C, 0x48, 0x54, 0x54,
    0x54, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x54, 0x54, 0x6C, 0x6C, 0x90,
    0x6C, 0x6C, 0x6C, 0x6C, 0x48, 0x48, 0x48, 0x48, 0x6C, 0x6C, 0x90, 0x6C,
    0x6C, 0x6C, 0x48, 0x60, 0x60, 0x60, 0x90, 0x90, 0x6C, 0x6C, 0x6C, 0x6C,
    0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0xC0, 0xC0,
    0xC0, 0x7E, 0x7E, 0x7E, 0x6C, 0x6C, 0xC0, 0xC0, 0x6C, 0x6C, 0x6C, 0x90,
    0x90, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0xA8,
    0x90, 0x54, 0x54, 0x60, 0x60, 0x60, 0xFF, 0xFF, 0xFF, 0xFF, 0x96, 0x96,
    0x96, 0xC4, 0x60, 0x30, 0xC0, 0xC0, 0xC0, 0x5A, 0x5A, 0xC0, 0xC0, 0xC0,
    0xC0, 0x90, 0x90, 0xA5, 0xA5,
};
s32 gSfxVolumes2[94] = {
    0x6C, 0x6C, 0x6C, 0xFF, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0xC0,
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0x90, 0x90, 0x90, 0xFF, 0xC0, 0x90, 0xC0,
    0xC0, 0xC0, 0x6C, 0x6C, 0x6C, 0xC0, 0x38, 0x38, 0x38, 0x38, 0x38, 0x6C,
    0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C,
    0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x90, 0xC0,
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0x7E,
    0x7E, 0x90, 0x90, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x7E, 0x7E, 0x7E, 0x7E,
    0x7E, 0x90, 0x90, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0xA0, 0x6C,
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
SongEntry gSongTable[18] = {
    SONG(00), SONG(01), SONG(02),
    SONG(03), SONG(04), SONG(05),
    SONG(06), SONG(07), SONG(08),
    SONG(09), SONG(10), SONG(11),
    SONG(12), SONG(13), SONG(14),
    SONG(15), SONG(16), SONG(17),
};

/* libmus scheduler callbacks */
musSched gMusSchedCallbacks = { Audio_SchedInstall, Audio_SchedWaitFrame, Audio_SchedDoTask };

static s32 sSfxNextReverb = 0; /* reverb of the next command-6 effect */

extern s32 sSfxNextVolume;              /* volume of the next command-6 effect */
extern s32 sSfxNextPan;              /* pan of the next command-6/7 effect */
extern musHandle sSfxHandle;        /* effect started by command 8 */
extern musHandle gSongHandle;        /* playing song */
extern s32 gCurSong;              /* loaded song, -1 = none */
extern s32 gSongTempo;              /* song tempo */
extern OSThread gAudioThread;         /* audio thread, followed by its 0x800-byte stack */
extern ThreadCmd gAudioCmdRing[16]; /* command ring; its address is the stack top */
extern s32 sAudioCmdNext;              /* next command slot */
extern s32 D_801044C4;
extern s32 D_801044C8;
extern ScClient sAudioSchedClient;
extern OSMesgQueue sAudioRetraceQueue; /* scheduler messages */
extern OSMesgQueue sAudioTaskDoneQueue; /* audio task done */
extern OSMesg sAudioRetraceMesgBuf[4];
extern OSMesg sAudioTaskDoneMesgBuf[4];
extern u8 sSfxBank0[];        /* effect bank 0 (bank2_tbl) */
extern u8 sSfxBank1[];        /* effect bank 1 (bank3_tbl) */
extern u8 sSfxBank2[];        /* effect bank 2 (bank4_tbl) */
extern u8 sSfxPtrBank0[];        /* bank2 pointer table */
extern u8 sSfxPtrBank1[];        /* bank3 pointer table */
extern u8 sSfxPtrBank2[];        /* bank4 pointer table */
extern u8 gSongBuffer[];        /* loaded song */
extern u8 gAudioHeap[];        /* libmus heap */
extern OSMesgQueue gAudioCmdQueue; /* commands for the audio thread */
extern u8 gMusicPtrBank[];        /* bank1 (music) pointer table */
extern OSMesg sAudioCmdMesgBuf[16];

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

/* Audio thread: initialises libmus and the banks, then runs posted commands.
 * Code layout and register allocation differ (the ROM keeps the song buffer address out of the
 * loop, reaches the shared emitter code by other paths and has 8 more bytes of frame). */
#ifdef NON_MATCHING
void Audio_ThreadMain(void *arg) {
    ThreadCmd *msg;
    Object *obj;
    s32 cmd;
    s32 val;
    s32 extra;

    Audio_InitMusic();
    Audio_LoadFxBanks();
    gCurSong = -1;
    gSongHandle = 0;
    D_801044C8 = 0;
    gSongTempo = 0x80;
    while (TRUE) {
        osRecvMesg(&gAudioCmdQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        cmd = msg->cmd;
        val = msg->arg;
        switch (cmd) {
            case 0:
                MusSetMasterVolume(MUSFLAG_SONGS, val);
                break;
            case 1:
                MusSetMasterVolume(MUSFLAG_EFFECTS, val);
                break;
            case 2:
                MusSetMasterVolume(MUSFLAG_SONGS | MUSFLAG_EFFECTS, val);
                break;
            case 3: /* play a song (restart it if it is the loaded one and has ended) */
                if (val == gCurSong) {
                    if (gSongHandle != 0) {
                        break;
                    }
                } else {
                    if (gSongHandle != 0) {
                        MusHandleStop(gSongHandle, 0);
                        gSongHandle = 0;
                    }
                    Audio_LoadSong(val, gSongBuffer);
                    gCurSong = val;
                }
                gSongHandle = MusStartSong(gSongBuffer);
                MusHandleSetTempo(gSongHandle, gSongTempo);
                break;
            case 4: /* stop the song */
                if (gSongHandle != 0) {
                    MusHandleStop(gSongHandle, 0);
                    gSongHandle = 0;
                    gCurSong = -1;
                    gSongTempo = 0x80;
                }
                break;
            case 5:
                MusFxBankSetSingle(sSfxBank0);
                MusStartEffect(val);
                break;
            case 6: /* effect of the current bank with the volume, pan and reverb of 10, 11, 12 */
                MusHandleSetReverb(MusStartEffect2(val, sSfxNextVolume, sSfxNextPan, 0, -1), sSfxNextReverb);
                sSfxNextReverb = 0;
                break;
            case 7:
                MusFxBankSetSingle(sSfxBank0);
                MusHandleSetReverb(MusStartEffect2(val, gSfxVolumes0[val], sSfxNextPan, 0, -1),
                                   sSfxNextReverb);
                sSfxNextReverb = 0;
                break;
            case 8:
                MusFxBankSetSingle(sSfxBank0);
                sSfxHandle = MusStartEffect(val);
                break;
            case 9:
                if (sSfxHandle != 0) {
                    MusHandleStop(sSfxHandle, 0);
                }
                break;
            case 10:
                sSfxNextVolume = val;
                break;
            case 11:
                sSfxNextPan = val;
                break;
            case 12:
                sSfxNextReverb = val;
                break;
            case 13:
                gSongTempo = val;
                if (gSongHandle != 0) {
                    MusHandleSetTempo(gSongHandle, val);
                }
                break;
            case 14:
                if (gSongHandle != 0) {
                    MusHandleSetVolume(gSongHandle, val);
                }
                break;
            case 15:
                if (gSongHandle != 0) {
                    MusHandleSetPan(gSongHandle, val);
                }
                break;
            case 17: /* start, repeat or update a sound emitter's effect */
                obj = (Object *)val;
                if (obj->vars.soundEmitter.playFx == -1) {
                    goto stop;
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
                    goto set_volume;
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
            case 18: /* update a sound emitter's effect */
                obj = (Object *)val;
                if (obj->vars.soundEmitter.playFx == -1) {
                    goto stop;
                }
                if (obj->vars.soundEmitter.handle == 0) {
                    obj->vars.soundEmitter.handle = 0;
                } else {
                    sSfxHandle = MusHandleAsk(obj->vars.soundEmitter.handle);
                    if (sSfxHandle == 0) {
                        obj->vars.soundEmitter.handle = 0;
                        goto set_reverb;
                    }
                }
            set_volume:
                MusHandleSetVolume(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.volume);
                MusHandleSetPan(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.pan);
            set_reverb:
                MusHandleSetReverb(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.reverb);
                MusHandleSetFreqOffset(obj->vars.soundEmitter.handle, obj->vars.soundEmitter.freqOffset / 10);
                break;
            stop:
                if (obj->vars.soundEmitter.handle != 0) {
                    MusHandleStop(obj->vars.soundEmitter.handle, 0);
                    obj->vars.soundEmitter.handle = 0;
                }
                break;
            case 19:
                MusSetMarkerCallback((void *)val);
                break;
            case 20: /* select the effect bank */
                if (val == 0) {
                    MusFxBankSetSingle(sSfxBank0);
                } else if (val == 1) {
                    MusFxBankSetSingle(sSfxBank1);
                } else {
                    MusFxBankSetSingle(sSfxBank2);
                }
                break;
            case 21:
            case 22:
                break;
        }
    }
}
#else
INCLUDE_ASM("src/game/core/audio", Audio_ThreadMain);
#endif

/* Plays effect fx of a bank at pos: volume and reverb fall off with the distance from D_800BD36C,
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
        dx = D_800BD36C->worldPos[0] - pos[0];
        dz = D_800BD36C->worldPos[2] - pos[2];
        dy = D_800BD36C->worldPos[1] - pos[1];
        angle = atan2s(dx, dz);
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        pan = 0x80 - MulSin(0x80, D_800BD350[2] - angle);
        if (pan < 0) {
            pan = 0;
        }
        if (pan > 0x100) {
            pan = 0x100;
        }
    } else {
        pan = 0x80;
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
            Audio_SendCmd(12, reverb * scale);
        }
        Audio_SendCmd(10, volume);
        Audio_SendCmd(11, pan);
        Audio_SendCmd(20, bank);
        Audio_SendCmd(6, fx);
    }
}

/* Removal callback of a sound emitter: stops its effect and frees the object. */
void SoundEmitter_Remove(Object *obj) {
    obj->vars.soundEmitter.playFx = -1;
    Audio_SendCmd(17, (s32)obj);
    Obj_Free(obj);
}

/* Per-frame callback of a sound emitter: while D_800BD36C is in range, (re)plays its effect with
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
    pan = 0x80;
    if (obj->vars.soundEmitter.range != 0) {
        dx = D_800BD36C->worldPos[0] - obj->worldPos[0];
        dz = D_800BD36C->worldPos[2] - obj->worldPos[2];
        dy = D_800BD36C->worldPos[1] - obj->worldPos[1];
        angle = atan2s(dx, dz);
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        pan = MulSin(0x80, D_800BD350[2] - angle) + 0x80;
        if (pan < 0) {
            pan = 0;
        }
        if (pan > 0x100) {
            pan = 0x100;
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
        if (obj->vars.soundEmitter.reverbMax <= 0x80) {
            obj->vars.soundEmitter.reverb = obj->vars.soundEmitter.reverbMax * scale;
        } else {
            obj->vars.soundEmitter.reverb = 0;
        }
        obj->vars.soundEmitter.freqOffset = 0;
        obj->vars.soundEmitter.pan = pan;
        obj->vars.soundEmitter.volume = volume;
        obj->vars.soundEmitter.playFx = obj->vars.soundEmitter.fx;
        Audio_SendCmd(17, (s32)obj);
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
    Audio_SendCmd(17, (s32)obj);
    obj->vars.soundEmitter.inRange = FALSE;
}

/* Creates a sound emitter object for effect fx of a bank, heard within range. */
Object *SoundEmitter_Create(s32 fx, s32 bank, s32 range) {
    Object *obj = Obj_Create(0x5B, 0, 0, 0);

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

/* Plays the song of an area (0-63); areas without one keep the current song. */
void Audio_PlayAreaSong(s32 area) {
    switch (area) {
        case 0:
        case 50:
            Audio_SendCmd(3, 0);
            break;
        case 4:
            Audio_SendCmd(3, 1);
            break;
        case 2:
            Audio_SendCmd(3, 4);
            break;
        case 8:
        case 19:
        case 52:
        case 53:
            Audio_SendCmd(3, 16);
            break;
        case 7:
        case 9:
        case 21:
            Audio_SendCmd(3, 13);
            break;
        case 6:
        case 11:
        case 61:
            Audio_SendCmd(3, 15);
            break;
        case 18:
            Audio_SendCmd(3, 17);
            break;
        case 3:
        case 60:
            Audio_SendCmd(3, 9);
            break;
        case 1:
        case 46:
        case 48:
        case 62:
        case 63:
            Audio_SendCmd(3, 5);
            break;
        case 12:
            Audio_SendCmd(3, 6);
            break;
        case 45:
            Audio_SendCmd(3, 11);
            break;
        case 51:
            Audio_SendCmd(3, 8);
            break;
        case 24: case 25: case 26: case 27: case 28: case 29: case 30:
        case 31: case 32: case 33: case 34: case 35: case 36: case 37:
        case 43: case 55: case 56: case 57: case 58: case 59:
            Audio_SendCmd(3, 12);
            break;
        case 38:
        case 40:
        case 42:
            Audio_SendCmd(3, 2);
            break;
        case 39:
        case 41:
            Audio_SendCmd(3, 3);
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

    for (i = 0; i < 18; i++) {
        gSongTable[i].size = gSongTable[i].end - gSongTable[i].start;
    }
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank1_ptr_ROM_START), gMusicPtrBank,
              CART(audio_bank1_ptr_ROM_END) - CART(audio_bank1_ptr_ROM_START), 1);
    config.control_flag = 0;
    config.channels = 24;
    config.sched = &gSched;
    config.thread_priority = 0x77;
    config.heap = gAudioHeap;
    config.heap_length = 0x20020;
    config.ptr = gMusicPtrBank;
    config.default_fxbank = NULL;
    config.fifo_length = 0x80;
    config.wbk = (u8 *)CART(audio_bank1_wave_ROM_START);
    config.syn_output_rate = 22050;
    config.syn_updates = 0x200;
    config.syn_rsp_cmds = 0x1000;
    config.syn_retraceCount = 1;
    config.syn_num_dma_bufs = 0x60;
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
        Audio_SendCmd(4, 0);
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
            Audio_SendCmd(4, 0);
        }
        Audio_SendCmd(0, gMusicVolume);
    }
}

/* Starts an effects volume fade by step per frame (mutes first if step reaches the ceiling). */
void Audio_SetSfxFade(s32 step) {
    if (step >= gSfxVolumeMax) {
        Audio_SendCmd(1, 0);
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
            Audio_SendCmd(1, 0);
        }
        Audio_SendCmd(1, gSfxVolume);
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
        gSongTempo = 0x80;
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
