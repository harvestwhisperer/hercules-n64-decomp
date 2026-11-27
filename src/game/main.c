#include "common.h"
#include "stdarg.h"
#include "PR/os_internal.h"
#include "lib/libultra/src/io/pirawread.h"
#include "src/game/audio.h"
#include "src/game/camera.h"
#include "src/game/dialog.h"
#include "src/game/fade.h"
#include "src/game/level.h"
#include "src/game/memory.h"
#include "src/game/object.h"
#include "src/game/pause.h"
#include "src/game/resource.h"
#include "src/game/sched.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/main.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/rsc.h"
#include "src/game/cont.h"
#include "src/game/tu_1FCA0.h"
#include "src/game/rumble.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_7A5D0.h"
#include "types/unknown.h"

/* Two 320x240 16-bit framebuffers, then the Z buffer; code and .bss must end below it. */
#define FRAMEBUFFER0 0x80200000
#define FRAMEBUFFER1 0x80225800
#define ZBUFFER      0x801DA800

/* Areas 0x18..0x2B and 0x37..0x3B: these fade with type 7 (others with type 2). */
#define AREA_IN_RANGES(a) (IN_RANGE(a, 0x18, 0x2C) || IN_RANGE(a, 0x37, 0x3C))

/* Threads */
extern OSThread D_800EBA00;     /* idle thread */
extern u64 D_800EBBB0[0x1000 / 8]; /* idle thread stack */
extern OSThread D_800ECBB0;     /* main thread */
extern u64 D_800ECD60[0x2000 / 8]; /* main thread stack */
extern OSMesg D_800EED60[8];    /* PI manager command messages */
extern OSMesgQueue D_800EED80;  /* PI manager command queue */
extern OSThread D_800EEDA0;     /* pre-NMI thread */
extern u64 D_800EEF50[0x400 / 8]; /* pre-NMI thread stack */
extern OSMesgQueue D_800EF350;  /* pre-NMI event queue */
extern OSMesg D_800EF368[1];

/* Frame state */
extern s32 D_800A9518;          /* milliseconds since the previous frame (at least 1) */
extern s32 D_800A9520;          /* a graphics task has been sent */
extern s32 D_800A9544;          /* restart requested */
extern s32 D_800A954C;          /* area change step (0..2) */
extern s32 D_800A9550;          /* D_800A9518, at most 1000 */
extern s32 D_800A955C;          /* clear color red */
extern s32 D_800A9560;          /* clear color blue */
extern s32 D_800A9564;          /* clear color green */
extern Vp D_800A9568[2];        /* [0]: the game's viewport */
extern Gfx D_800A9200[];
extern Gfx D_800A9240[];        /* RDP setup */
extern u16 D_800A9314[256];     /* palette loaded every frame */
extern u8 *D_800F0388;          /* display list limit */
extern u32 D_800F0A10;
extern u32 D_800F0E18;          /* NTSC LPN1 mode xScale at startup */
extern u32 D_800F0E1C;          /* NTSC LPN1 mode yScale at startup */
extern u32 D_800F0E20;          /* fill color of the clear */
extern u16 D_800F0E24;          /* perspective normalization */
extern s32 D_800F0E28;          /* screen shake amplitude */
extern OSTime D_800F0E48;       /* time of the previous frame (ns) */
extern Unk_800F1A98 D_800F1A98;
extern s32 D_800F1D78;          /* display list size in bytes */
extern Gfx *D_800F1D84;         /* display list start */
extern OSMesg D_800F1D90[1];
extern u32 D_800F1DB8;
extern ScTask D_800F1DC0[2];    /* graphics tasks, by framebuffer */
extern Unk_800F1A98 *D_800F1E78;
extern void *D_800F1E80;        /* base of segment 1 */
extern s32 D_800F1E90;          /* ms: frame finished */
extern s32 D_800F1E94;          /* ms: previous frame sent */
extern s32 D_800F1E98;          /* ms: frame sent */
extern u32 D_800F1E9C;          /* PAL LPN1 mode registers at startup (vStart, yScale) */
extern u32 D_800F1EA0;
extern u32 D_800F1EA4;
extern u32 D_800F1EA8;
extern s32 D_800F1EAC;          /* ms: frame build time */
extern s32 D_800F1EB0;          /* frames per second */
extern s32 D_800F1EB4;          /* ms: between frames sent */
extern s32 D_800F1EB8;          /* ms: waiting for the previous task */
extern OSTime D_800F1EC0;
extern u32 D_800F1EC8;
extern s32 D_800F2EE8;          /* screen shake amplitude of the last shake */

/* Globals of other objects (owner unknown) */
extern s32 D_800BCC78;
extern s32 D_800BCCB0;          /* near plane */
extern f32 D_800BCCC0[3];       /* reflection look-at point */
extern f32 D_800BCCD8[3];       /* reflection up vector */
extern f32 D_800BCCF0;          /* 120 / tan(field of view) */
extern s32 D_800BD2E0;
extern f32 D_800BD470[3];       /* reflection eye */
extern s32 D_800BDA14;
extern s32 D_800BDA2C;          /* music fade active */
extern s32 D_800BDA8C;
extern Object D_800BDB38;
extern s32 D_800BDCD8;
extern s32 D_800BDD4C;
extern f32 D_800BDDB8[3];
extern s32 D_800BDDCC, D_800BDDD4, D_800BDDD8, D_800BDDDC;
extern s32 D_800BDE9C;          /* use the reflection look-at */
extern s32 D_800C7EB4;
extern s32 D_800C8128;          /* effects fade active */
extern s32 D_800C8170;
extern s32 D_800C8178;          /* far plane */
extern s32 D_800C8190;          /* checkpoint to restore */
extern s32 D_800C8194;
extern Unk_80150860 gSaveFile[];
extern u8 main_BSS_END[];

/* Starts the idle thread (entry point after the boot stub). */
void boot(void *arg) {
    u32 buf[16];
#if !defined(VERSION_PAL)
    u32 i;
    u32 addr;
#endif

#if defined(VERSION_PAL)
    func_80009850();
    func_80009850();
    func_80009850();
    func_80009850();
    func_80009850();
    osInitialize();
#else
    osInitialize();
    addr = 0xFFB000;
    for (i = 0; i < 16; i++, addr += 4) {
        osPiRawReadIo(addr, &buf[i]);
    }
#endif
#if defined(VERSION_PAL)
    osCreateThread(&D_800EBA00, 1, idle, NULL, D_800EBBB0 + ARRAY_COUNT(D_800EBBB0), 10);
#else
    osCreateThread(&D_800EBA00, 1, idle, NULL, D_800EBBB0 + ARRAY_COUNT(D_800EBBB0), OS_PRIORITY_IDLE);
#endif
    osStartThread(&D_800EBA00);
}

/* Idle thread: starts the PI manager, the main thread and the pre-NMI thread, then idles. */
void idle(void *arg) {
#if defined(VERSION_PAL)
    osCreateMesgQueue(&D_800EF350, D_800EF368, ARRAY_COUNT(D_800EF368));
    osSetEventMesg(OS_EVENT_PRENMI, &D_800EF350, (OSMesg)SC_PRE_NMI_MSG);
    osCreateThread(&D_800EEDA0, 25, prenmi_proc, NULL, D_800EEF50 + ARRAY_COUNT(D_800EEF50), 127);
    osStartThread(&D_800EEDA0);
    func_80009850();
    func_80009850();
    osCreatePiManager(OS_PRIORITY_PIMGR, &D_800EED80, D_800EED60, ARRAY_COUNT(D_800EED60));
    osCreateThread(&D_800ECBB0, 3, mainproc, arg, D_800ECD60 + ARRAY_COUNT(D_800ECD60), 14);
    osStartThread(&D_800ECBB0);
#else
    osCreatePiManager(OS_PRIORITY_PIMGR, &D_800EED80, D_800EED60, ARRAY_COUNT(D_800EED60));
    osCreateThread(&D_800ECBB0, 3, mainproc, arg, D_800ECD60 + ARRAY_COUNT(D_800ECD60), 14);
    osStartThread(&D_800ECBB0);
    osCreateMesgQueue(&D_800EF350, D_800EF368, ARRAY_COUNT(D_800EF368));
    osSetEventMesg(OS_EVENT_PRENMI, &D_800EF350, (OSMesg)SC_PRE_NMI_MSG);
    osCreateThread(&D_800EEDA0, 25, prenmi_proc, NULL, D_800EEF50 + ARRAY_COUNT(D_800EEF50), 125);
    osStartThread(&D_800EEDA0);
#endif
    osSetThreadPri(NULL, OS_PRIORITY_IDLE);
    while (TRUE) {
    }
}

/* Writes D_800F1E9C..D_800F1EA8 back into the PAL LPN1 video mode's vStart and yScale. */
void func_800189EC(void) {
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].vStart = D_800F1E9C;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].vStart = D_800F1EA0;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].yScale = D_800F1EA4;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].yScale = D_800F1EA8;
}

/* Pre-NMI thread: on reset, silences audio, restores the video mode and blanks the screen. */
void prenmi_proc(void *arg) {
#if defined(VERSION_PAL)
    s32 i;
#else
    OSMesg msg;
    s32 i;
#endif

    while (TRUE) {
#if defined(VERSION_PAL)
        osRecvMesg(&D_800EF350, NULL, OS_MESG_BLOCK);
        func_800189EC();
        osViSetYScale(1.0f);
        osViBlack(TRUE);
        gPreNmi = TRUE;
        for (i = 0; i < 4; i++) {
            Rumble_StopNow(i);
        }
        Audio_MuteSfxNow();
        Audio_StopSongNow();
        func_80009850();
        __osSpSetPc(0);
#else
        osRecvMesg(&D_800EF350, &msg, OS_MESG_BLOCK);
        for (i = 0; i < 4; i++) {
            Rumble_StopNow(i);
        }
        Audio_MuteSfxNow();
        Audio_MuteSfxNow();
        Audio_MuteSfxNow();
        Audio_StopSongNow();
        Audio_StopSongNow();
        Audio_StopSongNow();
        func_800189EC();
        osViSetYScale(1.0f);
        osViBlack(TRUE);
#endif
        while (TRUE) {
        }
    }
}

#if defined(VERSION_PAL) && !defined(NON_MATCHING)
/* PAL: register use differs around the video mode edits (ours keeps &gSched in $s0 and
 * addresses fldRegs[0].vStart directly). */
INCLUDE_ASM("src/game/main", mainproc);
#else
/* Main thread: initializes the game, then runs frames; restarts when D_800A9544 is set. */
void mainproc(void *arg) {
    SetAllocTag(0x10);
    gFramebuffers[0] = (u16 *)FRAMEBUFFER0;
    gFramebuffers[1] = (u16 *)FRAMEBUFFER1;
    osCreateMesgQueue(&D_800F0E30, D_800F1D90, ARRAY_COUNT(D_800F1D90));
    D_800F0E18 = osViModeTable[OS_VI_NTSC_LPN1].comRegs.xScale;
    D_800F0E1C = osViModeTable[OS_VI_NTSC_LPN1].fldRegs[0].yScale;
    func_8001AA58(FALSE);
#if defined(VERSION_PAL)
    D_800F1E9C = osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].vStart;
    D_800F1EA0 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].vStart;
    D_800F1EA4 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].yScale;
    D_800F1EA8 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].yScale;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].vStart = 0x3B0258;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].vStart = 0x3B0258;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].yScale = 0x380;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].yScale = 0x380;
    scCreate(&gSched, OS_VI_PAL_LPN1, 1);
#else
    if (osTvType == OS_TV_MPAL) {
        scCreate(&gSched, OS_VI_MPAL_LPN1, 1);
    } else if (osTvType == OS_TV_NTSC) {
        scCreate(&gSched, OS_VI_NTSC_LPN1, 1);
    } else {
        while (TRUE) {
            osViBlack(TRUE);
        }
    }
#endif
    osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
    osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
    Audio_Init();
    Gfx_InitClient(&gSched);
    Cont_Init();
    Rumble_Init();
    if ((u8 *)ZBUFFER < main_BSS_END) {
        fatal_error("CODE TOO BIG");
    }
    D_800BCCF4 = 45.0f;
    Rsc_LoadIndex();
    func_800266F0();
    func_800269B8();
    Gfx_BeginFrame(FALSE);
    func_80026818();
    SetClearColor(0, 0, 0);
    while (TRUE) {
        while (!D_800A9544) {
            Game_Update();
        }
        D_800A9544 = FALSE;
        func_8001A9F0();
        func_8001AA30();
    }
}
#endif

/* One game frame: camera mode button, pending commands, object updates, then the frame swap. */
void Game_Update(void) {
    s32 type;
    s32 mode;

    if (D_800BCCD0 == 0 && D_800BDDD0 == 0 && (gContPressed[0] & 1) && D_801525A0 == 0 &&
        D_800BCC58 != 0x2C && D_800BCC58 != 0x31) {
        type = D_800BD2D0->unk_10;
        mode = D_800BCCE4->unk_28 + 1;
        if (type == 5) {
            D_800BDA34 = 0;
            D_800C8170 = -0x2000;
            if (IN_RANGE(D_800BCCE4->unk_28, 1, 5)) {
                if (mode >= 5) {
                    D_800BCCF4 = 45.0f;
                    mode = 2;
                }
            } else {
                mode = 666;
            }
        } else {
            if (D_800BD2D0->unk_48 == -1) {
                mode = 666;
            }
            if ((type == 1 || type == 2) && D_800BD2D0->unk_3C != 0) {
                mode = 666;
            }
            if (mode != 666 && IN_RANGE(D_800BCCE4->unk_28, 1, 4)) {
                if (mode >= 4) {
                    D_800BCCF4 = 45.0f;
                    mode = 2;
                }
            } else {
                mode = 666;
            }
        }
        if (mode != 666) {
            D_800BCCE4->unk_28 = -1;
            func_8002B800(D_800BCCE4, mode, 0);
        }
    }
    D_800BCCF0 = 120.0f / tanf(D_800BCCF4 * (f64)3.1415927f / 180.0);
    D_800BDD28 = 0;
    if (gDialogVars.unk_8C >= 0) {
        func_8002CFDC(gDialogVars.unk_8C);
        gDialogVars.unk_8C = -1;
    }
    if (gDialogVars.unk_90) {
        gDialogVars.unk_90 = FALSE;
        func_8002CEB4();
    }
    if (gDialogVars.unk_9C) {
        Mempak_RunCommand(gDialogVars.unk_9C);
    }
    if (D_800BDDD0) {
        Demo_Update();
    }
    if (D_800BDA2C) {
        Audio_UpdateMusicFade();
    }
    if (D_800C8128) {
        Audio_UpdateSfxFade();
    }
    if (gDialogVars.unk_B4) {
        Story_Command(gDialogVars.unk_B4);
    }
    if (D_800BDDC8) {
        func_8000C1B4(NULL, NULL, 0, D_800BDDC8);
    }
    if (gDialogVars.unk_C0 >= 0) {
        func_80019684(gDialogVars.unk_C0);
    }
    func_8001AB4C();
    Cont_Read(0);
    func_800183FC();
    Obj_UpdateAll();
    Frame_Advance();
    if (D_800BDD4C) {
        D_800BDD4C = 0;
    }
}

/* Runs a mempak command and stores its result in gDialogVars.unk_A0. */
void Mempak_RunCommand(s32 cmd) {
    switch (cmd) {
        case 1:
            gDialogVars.unk_A0 = func_8001E378();
            break;
        case 3:
            gDialogVars.unk_A0 = Mempak_SaveCheckpoint();
            break;
        case 5:
            gDialogVars.unk_A0 = func_8001E454();
            break;
        case 7:
            gDialogVars.unk_A0 = func_8001E5C8();
            break;
        case 9:
            gDialogVars.unk_A0 = func_8001E604();
            break;
        case 15:
            gDialogVars.unk_A0 = func_8001E6A4();
            break;
        case 16:
            gDialogVars.unk_A0 = func_8001E6B4();
            break;
        case 20:
            gDialogVars.unk_A0 = Mempak_KillPak(20);
            break;
        case 100:
            Checkpoint_Restore();
            break;
        case 101:
            Rumble_Reinit(0);
            break;
        default:
            fatal_error("bad mempak command id:%d\n", gDialogVars.unk_9C);
            break;
    }
    gDialogVars.unk_9C = 0;
}

/* Restores the game state from checkpoint D_800C8190 and fades in. */
void Checkpoint_Restore(void) {
    s32 slot = D_800C8190;
    s32 i;

    gDialogVars.unk_68 = gSaveFile[slot].unk_14;
    D_800BD450[0] = gSaveFile[slot].unk_18[0];
    D_800BD450[1] = gSaveFile[slot].unk_18[1];
    D_800BD450[2] = gSaveFile[slot].unk_18[2];
    D_800BD2D0 = NULL;
    D_800BCCB8 = gDialogVars.unk_68;
    func_80009F54(gSaveFile[slot].unk_10, 1);
    switch (D_800BD2D0->unk_10) {
        case 1:
        case 2:
            D_800BD2D0->unk_B4 = gSaveFile[slot].unk_18[0];
            break;
        case 3:
        case 4:
            D_800BD2D0->unk_B4 = gSaveFile[slot].unk_18[1];
            break;
        case 5:
            D_800BD2D0->unk_B4 = gSaveFile[slot].unk_18[2];
            break;
    }
    D_800BD2D0->unk_FC[0] = gSaveFile[slot].unk_24[0];
    D_800BD2D0->unk_FC[1] = gSaveFile[slot].unk_24[1];
    D_800BD2D0->unk_FC[2] = gSaveFile[slot].unk_24[2];
    D_800BD2D0->unk_4 = gSaveFile[slot].unk_30;
    D_800BD2D0->unk_8 = gSaveFile[slot].unk_34;
    D_800BD2D0->unk_C = gSaveFile[slot].unk_38;
    D_800BD2D0->unk_64 = D_800BD2D0->unk_FC[1];
    for (i = 0; i < 91; i++) {
        gItems[i][0] = gSaveFile[slot].unk_44[i];
    }
    gDialogVars = *&gSaveFile[slot].unk_1B0;
    D_800BDB38 = *&gSaveFile[slot].unk_320;
    D_800BDB38.unk_2C = (s32)D_800BD2D0;
    D_800BDB38.update = Obj_NoOp;
    D_800BDB38.unk_170 = D_800B4C40[D_800BDB38.unk_28].unk_0;
    D_800BDB38.destroy = Obj_Free;
    D_800C8194 = gSaveFile[slot].unk_4B8;
    D_800BDDB8[0] = gSaveFile[slot].unk_4BC[0];
    D_800BDDB8[1] = gSaveFile[slot].unk_4BC[1];
    D_800BDDB8[2] = gSaveFile[slot].unk_4BC[2];
    D_800BDA14 = gSaveFile[slot].unk_4C8;
    D_800BD2E0 = gSaveFile[slot].unk_4CC;
    D_800C7EB4 = gSaveFile[slot].unk_4D0;
    D_800BDDCC = gSaveFile[slot].unk_4D4;
    D_800BDDD4 = gSaveFile[slot].unk_4D8;
    D_800BDDD8 = gSaveFile[slot].unk_4DC;
    D_800BDDDC = gSaveFile[slot].unk_4E0;
    D_800BDA8C = gSaveFile[slot].unk_4E4;
    D_800BDCD8 = gSaveFile[slot].unk_4E8;
    D_800BDDB0 = TRUE;
    if (AREA_IN_RANGES(gSaveFile[slot].unk_10)) {
        gFadeState = 7;
        Fade_Start(0, 2);
    } else {
        gFadeState = 2;
        Fade_Start(0, 0);
    }
}

/* Loads an area (keeping the state saved in gDialogVars.unk_B8 if set) and fades in. */
void func_80019598(s32 area) {
    if (gDialogVars.unk_B8 >= 0) {
        func_80009F54(area, 0);
        func_80010AC0(gDialogVars.unk_B8);
        gDialogVars.unk_B8 = -1;
    } else {
        func_80009F54(area, 1);
    }
    if (AREA_IN_RANGES(area)) {
        gFadeState = 7;
        Fade_Start(0, 2);
    } else {
        gFadeState = 2;
        Fade_Start(0, 0);
    }
    D_800BCC78 = 0;
    func_8000E2E8(D_800BD2D0);
    gDialogVars.unk_AC = -1;
}

/* Area change in steps over several frames: fade out, load the area, fade in. */
void func_80019684(s32 area) {
    s32 resetCamera = FALSE;

    switch (D_800A954C) {
        case 0:
            gFadeState = 0;
            if (AREA_IN_RANGES(area)) {
                Fade_Start(1, 2);
            } else {
                Fade_Start(1, 0);
            }
            func_8000E3A4(D_800BD2D0);
            D_800A954C = 1;
            break;
        case 1:
            if (gFadeState == 2 || gFadeState == 7) {
                if (AREA_IN_RANGES(area)) {
                    D_800BCCE4->type = 7;
                    func_8002CD8C();
                } else if (AREA_IN_RANGES(D_800BCC58)) {
                    resetCamera = TRUE;
                }
                func_80009E74(area, D_800BD2D0->unk_10);
                if (gDialogVars.unk_BC >= 0) {
                    func_80009F54(area, 0);
                    func_80010AC0(gDialogVars.unk_BC);
                } else {
                    func_80009F54(area, 1);
                }
                if (resetCamera) {
                    func_8002CEB4();
                }
                if (AREA_IN_RANGES(area)) {
                    gFadeState = 7;
                    Fade_Start(0, 2);
                } else {
                    gFadeState = 2;
                    Fade_Start(0, 0);
                }
                D_800A954C = 2;
            }
            break;
        case 2:
            if (gFadeState == 0) {
                D_800BCC78 = 0;
                func_8000E2E8(D_800BD2D0);
                gDialogVars.unk_BC = -1;
                gDialogVars.unk_C0 = -1;
                D_800A954C = 0;
            }
            break;
    }
}

/* Ends the frame, starts the next one and updates the frame timing (gDeltaTime in seconds). */
void Frame_Advance(void) {
    Gfx_EndFrame();
    Gfx_BeginFrame(FALSE);
    func_8001A23C(D_800F1E78);
    D_800F1EC0 = D_800F0E48;
    D_800A9518 = Time_ElapsedMs(&D_800F0E48);
    gDeltaTime = (f32)D_800A9518 / 1000.0;
    if (gDeltaTime < 0.01) {
        gDeltaTime = 0.01f;
    }
    if (gDeltaTime > 0.2) {
        gDeltaTime = 0.2f;
    }
    if (D_800A9518 <= 0) {
        D_800A9518 = 1;
    }
    D_800F1EB0 = (s32)(f32)(1000.0 / (f32)D_800A9518) + 0.5;
    D_800A9550 = D_800A9518;
    if (D_800A9518 > 1000) {
        D_800A9550 = 1000;
    }
    D_800A9554 = (D_800A9550 + 8) >> 4;
    if (D_800A9554 <= 0) {
        D_800A9554 = 1;
    }
    D_800BDE08++;
    D_800A9528 = D_800A9518 / 10;
    if (D_800A9528 > 10) {
        D_800A9528 = 10;
    }
    D_800A952C += D_800A9528;
    func_80026818();
}

/* Sets the color the framebuffer is cleared to. */
void SetClearColor(s32 r, s32 g, s32 b) {
    D_800A955C = r;
    D_800A9564 = g;
    D_800A9560 = b;
}

/* Starts the frame's display list: segments, RSP/RDP setup, lights, Z and color clear.
 * With messageBox, only the message box area of fatal_error is cleared. */
void Gfx_BeginFrame(s32 messageBox) {
    s32 fb;

    D_800F1E78 = &D_800F1A98;
    func_800111A8(gDisplayListIndex);
    fb = gDisplayListIndex;
    D_800F1D84 = (Gfx *)D_800CC1E0[fb];
    D_800F0388 = D_800CC1D0[fb];
    gDisplayListIndex = fb ^ 1;
    gDisplayListHead = D_800F1D84;
    gSPSegment(gDisplayListHead++, 0, 0);
    gSPSegment(gDisplayListHead++, 1, osVirtualToPhysical(D_800F1E80));
    gDPPipelineMode(gDisplayListHead++, G_PM_NPRIMITIVE);
    gSPViewport(gDisplayListHead++, &D_800A9568[0]);
    gSPDisplayList(gDisplayListHead++, D_800A9240);
    gSPDisplayList(gDisplayListHead++, D_800A9200);
    gSPNumLights(gDisplayListHead++, NUMLIGHTS_2);
    gSPLight(gDisplayListHead++, &D_800A9598[gDisplayListIndex], 1);
    gSPLight(gDisplayListHead++, &D_800A95B8[gDisplayListIndex], 2);
    gSPLightColor(gDisplayListHead++, LIGHT_3, D_800F2EEC);
    gSPNumLights(gDisplayListHead++, NUMLIGHTS_2);
    D_800A9568[1].vp.vtrans[0] = RandRange(-6, 6) + 640;
    D_800A9568[1].vp.vtrans[1] = RandRange(-6, 6) + 480;
    gSPClipRatio(gDisplayListHead++, FRUSTRATIO_2);
    gDPSetScissor(gDisplayListHead++, G_SC_NON_INTERLACE, 0, 0, 320, 240);
    gSPSetGeometryMode(gDisplayListHead++, G_ZBUFFER);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_POINT);
    gDPLoadTLUT_pal256(gDisplayListHead++, D_800A9314);
    gDPSetDepthImage(gDisplayListHead++, OS_K0_TO_PHYSICAL(ZBUFFER));
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, OS_K0_TO_PHYSICAL(ZBUFFER));
    gDPSetFillColor(gDisplayListHead++, GPACK_ZDZ(G_MAXFBZ, 0) << 16 | GPACK_ZDZ(G_MAXFBZ, 0));
    gDPFillRectangle(gDisplayListHead++, 0, 0, 319, 239);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320,
                     OS_K0_TO_PHYSICAL(gFramebuffers[gFramebufferIndex]));
    D_800F0E20 = GPACK_RGBA5551(D_800A955C, D_800A9564, D_800A9560, 1) << 16 |
                 GPACK_RGBA5551(D_800A955C, D_800A9564, D_800A9560, 1);
    gDPSetFillColor(gDisplayListHead++, D_800F0E20);
    if (!messageBox) {
        if (D_800A9310) {
            gDPFillRectangle(gDisplayListHead++, 0, 0, 319, 239);
        }
    } else {
        gDPFillRectangle(gDisplayListHead++, 20, 10, 300, 60);
    }
    D_800F1DB8 = 0xFF;
    D_800F0A10 = 0xFF;
    D_800F1EC8 = 0xFF;
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
}

/* Ends the display list and sends it as a graphics task; records frame times. */
void Gfx_EndFrame(void) {
    s32 now;

    Fade_Update();
    gDPFullSync(gDisplayListHead++);
    gSPEndDisplayList(gDisplayListHead++);
    osWritebackDCacheAll();
    D_800F1E90 = Time_ElapsedMs(NULL);
    if (!D_800A9520) {
        D_800A9520 = TRUE;
    } else {
        Gfx_WaitFrame();
    }
    D_800F1EAC = D_800F1E90 - D_800F1E94;
    now = Time_ElapsedMs(NULL);
    D_800F1E98 = now;
    D_800F1EB4 = now - D_800F1E94;
    D_800F1EB8 = now - D_800F1E90;
    D_800F1E94 = now;
    D_800F1D78 = (u8 *)gDisplayListHead - (u8 *)D_800F1D84;
    Gfx_SendTask(&D_800F1DC0[gFramebufferIndex], D_800F1D84, D_800F1D78, 0, SC_SWAPBUFFER);
}

/* Loads the projection: perspective, then the view matrix. */
void func_8001A23C(Unk_800F1A98 *m) {
    s32 unused[10];

    guPerspective(&m->persp[gFramebufferIndex], &D_800F0E24, D_800BCCF4, -4.0f / 3.0f, D_800BCCB0, D_800C8178,
                  1.0f);
    gSPPerspNormalize(gDisplayListHead++, D_800F0E24);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&m->persp[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&m->view[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);
}

/* Milliseconds since *last (which is updated, in ns), or the current time in ms if last is NULL. */
s32 Time_ElapsedMs(OSTime *last) {
    OSTime prev;
    OSTime now;
    s32 ms;

    if (last == NULL) {
        ms = osGetTime() / (OS_CPU_COUNTER / 1000);
    } else {
        prev = *last;
        now = OS_CYCLES_TO_NSEC(osGetTime());
        *last = now;
        ms = (now - prev) / 1000000;
    }
    return ms;
}

/* Debug print: does nothing. */
void DebugPrintf(const char *fmt, ...) {
}

/* Formats the message (%c %C %s %d %x), then shows it on screen and hangs. */
void fatal_error(char *fmt, ...) {
    char buf[256];
    char *out = buf;
    va_list ap;
    char *s;
    s32 i;
    s32 c;

    for (i = 255; i >= 0; i--) {
        buf[i] = 0;
    }
    /* ap steps through the 4-byte argument slots after fmt; a char sits in a slot's last byte. */
    va_start(ap, fmt);
    while (*fmt != '\0') {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 'C':
                case 'c':
                    ap += 4;
                    *out++ = ap[3];
                    break;
                case 's':
                    ap += 4;
                    s = *(char **)ap;
                    memcpy(out, s, strlen(s) + 1);
                    out += strlen(out);
                    break;
                case 'd':
                    ap += 4;
                    itoa(*(s32 *)ap, out, 10);
                    out += strlen(out);
                    break;
                case 'x':
                    ap += 4;
                    itoa(*(s32 *)ap, out, 16);
                    out += strlen(out);
                    break;
                default:
                    ap += 4;
                    break;
            }
            fmt++;
        } else {
            c = *fmt++;
            if (c == '\n') {
                c = ' ';
            }
            if (c == '\r') {
                c = ' ';
            }
            *out++ = c;
        }
    }
    *out = '\0';
    DebugPrintf("\n\n%s\n\n", buf);
    gDisplayListIndex ^= 1;
    SetClearColor(0, 0, 0);
    Fade_Stop();
    Text_SetFont(0);
    for (i = 0; i < 3; i++) {
        Gfx_BeginFrame(TRUE);
        func_8001A23C(D_800F1E78);
        func_80026818();
        func_8001F3E4(30, 20);
        func_8001F28C(255, 255, 255, 255);
        Text_Puts(buf);
        Gfx_EndFrame();
    }
    while (TRUE) {
    }
}

/* Builds the frame's view (look-at with specular highlight, or the reflection look-at) and
 * projection matrices. */
void func_8001A64C(void) {
    s32 unused[10];
    f32 lx, ly, lz;

    lx = D_800A9598[gFramebufferIndex].l.dir[0];
    ly = D_800A9598[gFramebufferIndex].l.dir[1];
    lz = D_800A9598[gFramebufferIndex].l.dir[2];
    guPerspective(&D_800F1E78->persp[gFramebufferIndex], &D_800F0E24, D_800BCCF4, -4.0f / 3.0f, D_800BCCB0,
                  D_800C8178, 1.0f);
    guLookAtHilite(&D_800F1E78->view[gFramebufferIndex], &D_800F1E78->lookAt[gFramebufferIndex],
                   &D_800F1E78->hilite[gFramebufferIndex], 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1.0f, 0.0f,
                   lx, ly, lz, 100.0f, 0.0f, 0.0f, 32, 32);
    if (D_800BDE9C) {
        guLookAtReflect(&D_800F1E78->reflMtx[gFramebufferIndex], &D_800F1E78->reflLookAt[gFramebufferIndex],
                        D_800BD470[0], D_800BD470[1], D_800BD470[2], D_800BCCC0[0], D_800BCCC0[1],
                        D_800BCCC0[2], D_800BCCD8[0], D_800BCCD8[1], D_800BCCD8[2]);
        gSPLookAt(gDisplayListHead++, &D_800F1E78->reflLookAt[gFramebufferIndex]);
    } else {
        gSPLookAt(gDisplayListHead++, &D_800F1E78->lookAt[gFramebufferIndex]);
    }
    gSPPerspNormalize(gDisplayListHead++, D_800F0E24);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&D_800F1E78->persp[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&D_800F1E78->view[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);
}

/* Sets tile 0's size for the specular highlight texture (32x32). */
void func_8001A978(void) {
    gDPSetHilite1Tile(gDisplayListHead++, 0, &D_800F1E78->hilite[gFramebufferIndex], 32, 32);
}

/* Restart: destroys all objects and frees the level's resources. */
void func_8001A9F0(void) {
    Obj_DestroyAll();
    Obj_ResetPool();
    Resource_FreeAll();
    SetClearColor(0, 0, 0);
}

void func_8001AA30(void) {
    ModelSlots_Clear();
    func_80026718();
}

/* Resets the viewport to the full 320x240 screen; with setMode, also the NTSC LPN1 video mode. */
void func_8001AA58(s32 setMode) {
    D_800A9568[0].vp.vscale[0] = 640;
    D_800A9568[0].vp.vtrans[0] = 640;
    D_800A9568[0].vp.vscale[1] = 480;
    D_800A9568[0].vp.vtrans[1] = 480;
    if (setMode) {
        osViSetMode(&osViModeTable[OS_VI_NTSC_LPN1]);
        osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
        osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
    }
}

/* Shakes the screen by up to amplitude pixels (quarter pixels of the viewport) this frame. */
void ScreenShake(s32 amplitude) {
    D_800A9568[0].vp.vtrans[0] = RandRange(-amplitude, amplitude) + 640;
    D_800A9568[0].vp.vtrans[1] = RandRange(-amplitude, amplitude) + 480;
    D_800F0E28 = amplitude;
    Rumble_SendCmd(3, 0);
    Rumble_SendCmd(2, 2);
    Rumble_SendCmd(4, 0);
}

/* Ends this frame's screen shake. */
void func_8001AB4C(void) {
    D_800A9568[0].vp.vtrans[0] = 640;
    D_800A9568[0].vp.vtrans[1] = 480;
    D_800F2EE8 = D_800F0E28;
    D_800F0E28 = 0;
}

s32 func_8001AB84(void) {
    return D_800F2EE8;
}
