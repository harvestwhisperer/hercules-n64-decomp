#include "common.h"
#include "PR/ucode.h"
#include "lib/libmus/src/player.h"
#include "src/game/audio.h"
#include "types/unknown.h"
#include "src/game/sched.h"
#include "src/game/tu_0A450.h"
#include "src/game/object.h"
#include "src/game/tu_19450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"

/* Cartridge address of a ROM offset (PI domain 1 through KSEG1). */
#define CART(rom) ((u32)(rom) + 0xB0000000)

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
extern s32 gSfxVolumes0[];
extern s32 gSfxVolumes1[];
extern s32 gSfxVolumes2[];
extern Unk_800B4A54 gSongTable[18]; /* songs */
extern musSched gMusSchedCallbacks;          /* libmus scheduler callbacks */
extern s32 D_800B4B38;               /* reverb of the next command-6 effect */

extern s32 D_80103A74;              /* volume of the next command-6 effect */
extern s32 D_80103A78;              /* pan of the next command-6/7 effect */
extern musHandle D_80103A7C;        /* effect started by command 8 */
extern musHandle gSongHandle;        /* playing song */
extern s32 gCurSong;              /* loaded song, -1 = none */
extern s32 gSongTempo;              /* song tempo */
extern OSThread gAudioThread;         /* audio thread, followed by its 0x800-byte stack */
extern Unk_80104440 gAudioCmdRing[16]; /* command ring; its address is the stack top */
extern s32 D_801044C0;              /* next command slot */
extern s32 D_801044C4;
extern s32 D_801044C8;
extern ScClient D_801044D0;
extern OSMesgQueue D_801044E0; /* scheduler messages */
extern OSMesgQueue D_80104500; /* audio task done */
extern OSMesg D_80104520[4];
extern OSMesg D_80104530[4];
extern u8 D_80104540[];        /* effect bank 0 (bank2_tbl) */
extern u8 D_80105510[];        /* effect bank 1 (bank3_tbl) */
extern u8 D_80106578[];        /* effect bank 2 (bank4_tbl) */
extern u8 D_80107008[];        /* bank2 pointer table */
extern u8 D_8010D4D0[];        /* bank3 pointer table */
extern u8 D_801137A8[];        /* bank4 pointer table */
extern u8 gSongBuffer[];        /* loaded song */
extern u8 gAudioHeap[];        /* libmus heap */
extern OSMesgQueue gAudioCmdQueue; /* commands for the audio thread */
extern u8 gMusicPtrBank[];        /* bank1 (music) pointer table */
extern OSMesg D_80145378[16];

extern s32 D_800BD464; /* music volume */
extern s32 D_800BDA2C; /* music volume change per frame */
extern s32 D_800BDD5C; /* effects volume */
extern s32 D_800C8128; /* effects volume change per frame */

/* Starts the audio thread and its command queue. */
void Audio_Init(void) {
    D_801044C4 = 0;
    D_801044C0 = 0;
    osCreateMesgQueue(&gAudioCmdQueue, D_80145378, 16);
    osCreateThread(&gAudioThread, 4, Audio_ThreadMain, NULL, gAudioCmdRing, 15);
    osStartThread(&gAudioThread);
}

/* Posts a command to the audio thread. */
void Audio_SendCmd(s32 cmd, s32 arg) {
    gAudioCmdRing[D_801044C0].arg = arg;
    gAudioCmdRing[D_801044C0].cmd = cmd;
    osSendMesg(&gAudioCmdQueue, &gAudioCmdRing[D_801044C0], OS_MESG_BLOCK);
    D_801044C0++;
    if (D_801044C0 == 16) {
        D_801044C0 = 0;
    }
}

/* Audio thread: initialises libmus and the banks, then runs posted commands.
 * Code layout and register allocation differ (the ROM keeps the song buffer address out of the
 * loop, reaches the shared emitter code by other paths and has 8 more bytes of frame). */
#ifdef NON_MATCHING
void Audio_ThreadMain(void *arg) {
    Unk_80104440 *msg;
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
                MusFxBankSetSingle(D_80104540);
                MusStartEffect(val);
                break;
            case 6: /* effect of the current bank with the volume, pan and reverb of 10, 11, 12 */
                MusHandleSetReverb(MusStartEffect2(val, D_80103A74, D_80103A78, 0, -1), D_800B4B38);
                D_800B4B38 = 0;
                break;
            case 7:
                MusFxBankSetSingle(D_80104540);
                MusHandleSetReverb(MusStartEffect2(val, gSfxVolumes0[val], D_80103A78, 0, -1),
                                   D_800B4B38);
                D_800B4B38 = 0;
                break;
            case 8:
                MusFxBankSetSingle(D_80104540);
                D_80103A7C = MusStartEffect(val);
                break;
            case 9:
                if (D_80103A7C != 0) {
                    MusHandleStop(D_80103A7C, 0);
                }
                break;
            case 10:
                D_80103A74 = val;
                break;
            case 11:
                D_80103A78 = val;
                break;
            case 12:
                D_800B4B38 = val;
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
                if (obj->unk_54 == -1) {
                    goto stop;
                }
                if (obj->unk_40 == 0) {
                    if (obj->unk_30 == 0) {
                        if (obj->unk_88 == 0) {
                            MusFxBankSetSingle(D_80104540);
                        } else if (obj->unk_88 == 1) {
                            MusFxBankSetSingle(D_80105510);
                        } else {
                            MusFxBankSetSingle(D_80106578);
                        }
                        obj->unk_40 = MusStartEffect2(obj->unk_54, obj->unk_50, obj->unk_4C.w, 0, -1);
                        goto set_reverb;
                    }
                } else if (MusHandleAsk(obj->unk_40)) {
                    goto set_volume;
                }
                if (func_80025B14(obj)) {
                    if (obj->unk_88 == 0) {
                        MusFxBankSetSingle(D_80104540);
                    } else if (obj->unk_88 == 1) {
                        MusFxBankSetSingle(D_80105510);
                    } else {
                        MusFxBankSetSingle(D_80106578);
                    }
                    obj->unk_40 = MusStartEffect2(obj->unk_54, obj->unk_50, obj->unk_4C.w, 0, -1);
                    extra = 0;
                    if (obj->unk_5C != 0 || obj->unk_60 != 0) {
                        extra = guRandom() % obj->unk_60 + 1;
                    }
                    if (obj->unk_30 != 0) {
                        obj->unk_20 = (obj->unk_30 + extra) * 100;
                    } else {
                        obj->unk_20 = 0;
                    }
                }
                goto set_reverb;
            case 18: /* update a sound emitter's effect */
                obj = (Object *)val;
                if (obj->unk_54 == -1) {
                    goto stop;
                }
                if (obj->unk_40 == 0) {
                    obj->unk_40 = 0;
                } else {
                    D_80103A7C = MusHandleAsk(obj->unk_40);
                    if (D_80103A7C == 0) {
                        obj->unk_40 = 0;
                        goto set_reverb;
                    }
                }
            set_volume:
                MusHandleSetVolume(obj->unk_40, obj->unk_50);
                MusHandleSetPan(obj->unk_40, obj->unk_4C.w);
            set_reverb:
                MusHandleSetReverb(obj->unk_40, obj->unk_44);
                MusHandleSetFreqOffset(obj->unk_40, obj->unk_48 / 10);
                break;
            stop:
                if (obj->unk_40 != 0) {
                    MusHandleStop(obj->unk_40, 0);
                    obj->unk_40 = 0;
                }
                break;
            case 19:
                MusSetMarkerCallback((void *)val);
                break;
            case 20: /* select the effect bank */
                if (val == 0) {
                    MusFxBankSetSingle(D_80104540);
                } else if (val == 1) {
                    MusFxBankSetSingle(D_80105510);
                } else {
                    MusFxBankSetSingle(D_80106578);
                }
                break;
            case 21:
            case 22:
                break;
        }
    }
}
#else
INCLUDE_ASM("src/game/audio", Audio_ThreadMain);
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
        dx = D_800BD36C->unk_FC[0] - pos[0];
        dz = D_800BD36C->unk_FC[2] - pos[2];
        dy = D_800BD36C->unk_FC[1] - pos[1];
        angle = atan2s(dx, dz);
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        pan = 0x80 - func_8001C724(0x80, D_800BD350[2] - angle);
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
    obj->unk_54 = -1;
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

    if (obj->unk_90 == 0) {
        goto stop;
    }
    if (obj->unk_8C != 0) {
        obj->unk_8C -= D_800A9528;
        if (obj->unk_8C > 0) {
            return;
        }
        obj->unk_8C = 0;
    }
    dist = 0.0f;
    pan = 0x80;
    if (obj->unk_38 != 0) {
        dx = D_800BD36C->unk_FC[0] - obj->unk_FC[0];
        dz = D_800BD36C->unk_FC[2] - obj->unk_FC[2];
        dy = D_800BD36C->unk_FC[1] - obj->unk_FC[1];
        angle = atan2s(dx, dz);
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        pan = func_8001C724(0x80, D_800BD350[2] - angle) + 0x80;
        if (pan < 0) {
            pan = 0;
        }
        if (pan > 0x100) {
            pan = 0x100;
        }
    }
    if (obj->unk_38 >= (s32)dist) {
        obj->unk_3C = TRUE;
        if (dist == 0.0f) {
            scale = 1.0f;
            if (obj->unk_88 == 0) {
                volume = gSfxVolumes0[obj->unk_34];
            } else if (obj->unk_88 == 1) {
                volume = gSfxVolumes1[obj->unk_34];
            } else {
                volume = gSfxVolumes2[obj->unk_34];
            }
        } else {
            dist -= 500.0f;
            scale = (obj->unk_38 - dist) / obj->unk_38;
            /* bank 1 takes its volume from bank 2's table here */
            if (obj->unk_88 == 0) {
                base = gSfxVolumes0[obj->unk_34];
            } else {
                base = gSfxVolumes2[obj->unk_34];
            }
            volume = base * scale;
        }
        if (obj->unk_2C <= 0x80) {
            obj->unk_44 = obj->unk_2C * scale;
        } else {
            obj->unk_44 = 0;
        }
        obj->unk_48 = 0;
        obj->unk_4C.w = pan;
        obj->unk_50 = volume;
        obj->unk_54 = obj->unk_34;
        Audio_SendCmd(17, (s32)obj);
        return;
    }
    if (!obj->unk_3C) {
        return;
    }
    extra = 0;
    if (obj->unk_5C != 0 || obj->unk_60 != 0) {
        extra = guRandom() % obj->unk_60 + 1;
    }
    if (obj->unk_30 != 0) {
        obj->unk_20 = (obj->unk_30 + extra) * 100;
    } else {
        obj->unk_20 = 0;
    }
stop:
    obj->unk_54 = -1;
    Audio_SendCmd(17, (s32)obj);
    obj->unk_3C = FALSE;
}

/* Creates a sound emitter object for effect fx of a bank, heard within range. */
Object *SoundEmitter_Create(s32 fx, s32 bank, s32 range) {
    Object *obj = Obj_Create(0x5B, 0, 0, 0);

    obj->unk_90 = TRUE;
    obj->unk_170 = SoundEmitter_Update;
    obj->update = Obj_NoOp;
    obj->unk_2C = 0;
    obj->unk_30 = 0;
    obj->unk_34 = fx;
    obj->unk_38 = range;
    obj->unk_3C = FALSE;
    obj->unk_40 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = 0;
    obj->unk_88 = bank;
    obj->destroy = SoundEmitter_Remove;
    return obj;
}

/* Plays the song of an area (0-63); areas without one keep the current song. */
void func_800243E0(s32 area) {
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
            osPiStartDma(&mb, OS_MESG_PRI_HIGH, OS_READ, devAddr, dramAddr, len, &D_800F0E30);
        } else {
            osPiStartDma(&mb, OS_MESG_PRI_NORMAL, OS_READ, devAddr, dramAddr, len, &D_800F0E30);
        }
        osRecvMesg(&D_800F0E30, &msg, OS_MESG_BLOCK);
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
    PiDmaRead(CART(audio_bank2_ptr_ROM_START), D_80107008,
              CART(audio_bank2_ptr_ROM_END) - CART(audio_bank2_ptr_ROM_START), 1);
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank2_tbl_ROM_START), D_80104540,
              CART(audio_bank2_tbl_ROM_END) - CART(audio_bank2_tbl_ROM_START), 1);
    MusPtrBankInitialize(D_80107008, (void *)CART(audio_bank2_wave_ROM_START));
    MusFxBankInitialize(D_80104540);
    MusFxBankSetPtrBank(D_80104540, D_80107008);

    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank3_ptr_ROM_START), D_8010D4D0,
              CART(audio_bank3_ptr_ROM_END) - CART(audio_bank3_ptr_ROM_START), 1);
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank3_tbl_ROM_START), D_80105510,
              CART(audio_bank3_tbl_ROM_END) - CART(audio_bank3_tbl_ROM_START), 1);
    MusPtrBankInitialize(D_8010D4D0, (void *)CART(audio_bank3_wave_ROM_START));
    MusFxBankInitialize(D_80105510);
    MusFxBankSetPtrBank(D_80105510, D_8010D4D0);

    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank4_ptr_ROM_START), D_801137A8,
              CART(audio_bank4_ptr_ROM_END) - CART(audio_bank4_ptr_ROM_START), 1);
    while (osPiGetStatus() != 0) {
    }
    PiDmaRead(CART(audio_bank4_tbl_ROM_START), D_80106578,
              CART(audio_bank4_tbl_ROM_END) - CART(audio_bank4_tbl_ROM_START), 1);
    MusPtrBankInitialize(D_801137A8, (void *)CART(audio_bank4_wave_ROM_START));
    MusFxBankInitialize(D_80106578);
    MusFxBankSetPtrBank(D_80106578, D_801137A8);
}

/* libmus scheduler 'install' callback: registers with the game scheduler. */
void Audio_SchedInstall(void) {
    osCreateMesgQueue(&D_801044E0, D_80104520, 4);
    osCreateMesgQueue(&D_80104500, D_80104530, 4);
    scAddClient(&gSched, &D_801044D0, &D_801044E0);
}

/* libmus scheduler 'waitframe' callback: waits for a retrace, dropping missed ones. */
void Audio_SchedWaitFrame(void) {
    s16 *msg;

    do {
        osRecvMesg(&D_801044E0, (OSMesg *)&msg, OS_MESG_BLOCK);
        osRecvMesg(&D_801044E0, NULL, OS_MESG_NOBLOCK);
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
    t.msgQ = &D_80104500;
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
    osRecvMesg(&D_80104500, NULL, OS_MESG_BLOCK);
}

/* Fades music and effects out over frames frames. */
void Audio_FadeOut(s32 frames) {
    s32 step;

    step = D_800BD464 / frames;
    if (step == 0) {
        step = D_800BD464;
    }
    Audio_SetMusicFade(-step);
    step = D_800BDD5C / frames;
    if (step == 0) {
        step = D_800BDD5C;
    }
    Audio_SetSfxFade(-step);
}

/* Starts a music volume fade by step per frame (stops the song first if step reaches the ceiling). */
void Audio_SetMusicFade(s32 step) {
    if (step >= D_800BDA1C) {
        Audio_SendCmd(4, 0);
    }
    D_800BDA2C = step;
    Audio_UpdateMusicFade();
}

/* Per-frame music fade: ends at the ceiling, or below 16 by stopping the song. */
void Audio_UpdateMusicFade(void) {
    if (D_800BDA2C != 0) {
        D_800BD464 += D_800BDA2C;
        if (D_800BD464 >= D_800BDA1C) {
            D_800BDA2C = 0;
            D_800BD464 = D_800BDA1C;
        } else if (D_800BD464 < 16) {
            D_800BDA2C = 0;
            D_800BD464 = 15;
            Audio_SendCmd(4, 0);
        }
        Audio_SendCmd(0, D_800BD464);
    }
}

/* Starts an effects volume fade by step per frame (mutes first if step reaches the ceiling). */
void Audio_SetSfxFade(s32 step) {
    if (step >= D_800C7FA0) {
        Audio_SendCmd(1, 0);
    }
    D_800C8128 = step;
    Audio_UpdateSfxFade();
}

/* Per-frame effects fade: ends at the ceiling, or below 16 after muting. */
void Audio_UpdateSfxFade(void) {
    if (D_800C8128 != 0) {
        D_800BDD5C += D_800C8128;
        if (D_800BDD5C >= D_800C7FA0) {
            D_800C8128 = 0;
            D_800BDD5C = D_800C7FA0;
        } else if (D_800BDD5C < 16) {
            D_800C8128 = 0;
            D_800BDD5C = 15;
            Audio_SendCmd(1, 0);
        }
        Audio_SendCmd(1, D_800BDD5C);
    }
}

/* Mutes the effects at once (not through the audio thread). */
void Audio_MuteSfxNow(void) {
    MusSetMasterVolume(MUSFLAG_EFFECTS, 0);
}

/* Restores the effects volume to its ceiling at once. */
void Audio_RestoreSfxVolumeNow(void) {
    MusSetMasterVolume(MUSFLAG_EFFECTS, D_800C7FA0);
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
