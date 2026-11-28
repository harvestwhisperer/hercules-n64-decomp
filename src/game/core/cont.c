#include "common.h"
#include "src/game/core/cont.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/main.h"
#include "src/game/ui/save.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "types/audio.h"

/* Controller Pak file identity: company "60", game "NHCE" (PAL "NHCP"). */
#define PAK_COMPANY_CODE 0x3630
#if defined(VERSION_PAL)
#define PAK_GAME_CODE 0x4E484350
#else
#define PAK_GAME_CODE 0x4E484345
#endif

extern s32 sRumblePakFound[MAXCONTROLLERS]; /* rumble pak found, per port */
extern s32 D_800AE014[MAXCONTROLLERS];
extern s32 gPakDamaged;      /* Controller Pak damaged or inconsistent */
extern s32 gPakReady;      /* Controller Pak initialised */
extern s32 sSiLockCreated;      /* SI lock queue created */
extern s32 sRumbleProbeFrame;      /* frame of the last rumble pak probe */
extern s32 sPakFilesUsed;      /* Controller Pak: files used */
extern s32 gPakFreeBytes;      /* Controller Pak: free bytes */
extern s32 sPakChanged;      /* Controller Pak changed */
extern s32 sPakNoSaveFile;      /* save file not found */
extern s32 sPakLockHeld;      /* SI lock held by the Controller Pak functions */
extern char gPakCharTable[];   /* Controller Pak characters from code 15 on */
extern s32 sPakRepairTried;

extern OSMesg sMotorMesgBuf[];       /* motor command queue buffer */
extern OSThread sMotorThread;       /* motor thread */
extern u8 sMotorStack[0x2000];     /* motor thread stack */
extern OSContStatus sContStatus[MAXCONTROLLERS];
extern OSMesg sSiLockMesgBuf[4];
extern u8 sPakPlugged;             /* Controller Pak plugged, bit per port */
extern OSMesgQueue gSiMesgQueue;    /* SI events */
extern u32 sContPrevButtons[4];            /* buttons held last frame */
extern char sPakNameBuf[0x100];    /* file name conversion buffer */
extern u8 sContConnected;             /* controller connected, bit per port */
extern OSMesgQueue sSiLockQueue;    /* SI lock (one message = free) */
extern OSPfs gPfs[MAXCONTROLLERS];
extern MotorCmd sMotorCmd;   /* motor command */
extern OSMesg sSiMesgBuf;
extern OSMesgQueue sMotorQueue;    /* motor commands */
extern OSContPad sContPads[MAXCONTROLLERS];

extern s32 gSaveSlot;            /* checkpoint slot */
extern s32 gZLatch;

/* Creates the SI lock queue, free. */
void SiLock_Init(void) {
    sSiLockCreated = TRUE;
    osCreateMesgQueue(&sSiLockQueue, sSiLockMesgBuf, 4);
    osSendMesg(&sSiLockQueue, NULL, OS_MESG_NOBLOCK);
}

/* Takes the SI lock (blocking). */
void SiLock_Take(void) {
    OSMesg msg;

    if (!sSiLockCreated) {
        SiLock_Init();
    }
    osRecvMesg(&sSiLockQueue, &msg, OS_MESG_BLOCK);
}

/* Releases the SI lock. */
void SiLock_Release(void) {
    osSendMesg(&sSiLockQueue, NULL, OS_MESG_NOBLOCK);
}

/* Motor thread: starts or stops the rumble pak motor of a port on each command. */
void Rumble_MotorThread(void *arg) {
    MotorCmd *msg;
    s32 start;
    s32 port;

    while (TRUE) {
        osRecvMesg(&sMotorQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        SiLock_Take();
        start = msg->start;
        port = msg->port;
        switch (start) {
            case 1:
                if (sRumblePakFound[port] && osMotorStart(&gPfs[port]) == 0) {
                    gRumbleMotorOn[port] = TRUE;
                }
                break;
            case 0:
                if (sRumblePakFound[port]) {
                    osMotorInit(&gSiMesgQueue, &gPfs[port], port);
                    if (osMotorStop(&gPfs[port]) == 0) {
                        gRumbleMotorOn[port] = FALSE;
                    }
                }
                break;
        }
        SiLock_Release();
    }
}

/* Starts the motor of a port; at most every 300 frames first probes the rumble pak again,
 * and posts mempak command 101 when it is gone. */
void Rumble_MotorOn(s32 port) {
    if (gFrameCount - sRumbleProbeFrame > 300) {
        sRumbleProbeFrame = gFrameCount;
        Rumble_Probe(port);
        if (sRumblePakFound[port] != 1) {
            gDialogVars.mempakCommand = 101;
        }
    }
    if (sRumblePakFound[port] == 1) {
        sMotorCmd.start = 1;
        sMotorCmd.port = port;
        osSendMesg(&sMotorQueue, &sMotorCmd, OS_MESG_BLOCK);
    }
}

/* Stops the motor of a port. */
void Rumble_MotorOff(s32 port) {
    sMotorCmd.start = 0;
    sMotorCmd.port = port;
    osSendMesg(&sMotorQueue, &sMotorCmd, OS_MESG_BLOCK);
}

/* Stops the motor of a port directly (pre-NMI). */
void Rumble_StopNow(s32 port) {
    OSPfs *pfs = &gPfs[port];

    if (osMotorInit(&gSiMesgQueue, pfs, port) == 0) {
        osMotorStop(pfs);
    }
}

/* Reads the controllers; for controller 0 updates the held, pressed and stick globals.
 * Returns the connected-controller bits. */
u8 Cont_Read(s32 port) {
    u32 buttons;

    if (port < 0) {
        return 0;
    }
    SiLock_Take();
    osContStartReadData(&gSiMesgQueue);
    osRecvMesg(&gSiMesgQueue, NULL, OS_MESG_BLOCK);
    SiLock_Release();
    osContGetReadData(sContPads);
    if (sContConnected & 1) {
        u32 *prev;

        buttons = sContPads[0].button;
        prev = &sContPrevButtons[0];
        gContHeld[0] = buttons;
        gContStickX[0] = sContPads[0].stick_x;
        gContStickY[0] = sContPads[0].stick_y;
        gContPressed[0] = (buttons ^ *prev) & buttons;
        *prev = buttons;
    }
    if (gContPressed[0] & Z_TRIG) {
        gZLatch = TRUE;
    }
    return sContConnected;
}

/* Initialises the controllers, the motor thread and the Controller Pak of port 0. */
void Cont_Init(void) {
    osCreateMesgQueue(&gSiMesgQueue, &sSiMesgBuf, 1);
    osSetEventMesg(OS_EVENT_SI, &gSiMesgQueue, (OSMesg)1);
    osCreateMesgQueue(&sMotorQueue, sMotorMesgBuf, 1);
    osCreateThread(&sMotorThread, 8, Rumble_MotorThread, NULL, sMotorStack + sizeof(sMotorStack), 15);
    osStartThread(&sMotorThread);
    osContInit(&gSiMesgQueue, &sContConnected, sContStatus);
    osPfsIsPlug(&gSiMesgQueue, &sPakPlugged);
    gPakReady = FALSE;
    Pak_Identify();
}

/* Identifies the pak in port 0: 0 none, 1 Controller Pak, 2 rumble pak, 3 damaged pak. */
s32 Pak_Identify(void) {
    s32 port = 0;
    s32 result = 0;
    s32 ret;

    sRumblePakFound[port] = FALSE;
    gRumbleMotorOn[port] = FALSE;
    D_800AE014[port] = 0;
    if (sPakPlugged & (1 << port)) {
        ret = osPfsInitPak(&gSiMesgQueue, &gPfs[port], port);
        if (ret == PFS_ERR_ID_FATAL || ret == PFS_ERR_DEVICE) {
            if (ret == PFS_ERR_ID_FATAL) {
                gPakDamaged = TRUE;
                result = 3;
            } else {
                gPakDamaged = FALSE;
            }
            sPakPlugged &= ~(1 << port);
            if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
                result = 2;
                Rumble_MotorOff(port);
                sRumblePakFound[port] = TRUE;
                gPakDamaged = FALSE;
            }
            return result;
        }
        gPakReady = result = 1;
    }
    return result;
}

/* Rescans the Controller Pak and returns the number of files used. */
s32 Pak_GetFilesUsed(s32 init) {
    Pak_Scan(init);
    return sPakFilesUsed;
}

/* Controller connected in a port. */
s32 Cont_IsConnected(s32 port) {
    return sContConnected & (1 << port);
}

/* Controller Pak plugged in a port. */
s32 Pak_IsPlugged(s32 port) {
    return sPakPlugged & (1 << port);
}

/* Rumble pak found in a port. */
s32 Rumble_IsPresent(s32 port) {
    return sRumblePakFound[port];
}

/* Polls the pak bits and returns whether a pak is plugged in a port. */
s32 Pak_PollPlugged(s32 port) {
    Pak_Lock();
    osPfsIsPlug(&gSiMesgQueue, &sPakPlugged);
    Pak_Unlock();
    return Pak_IsPlugged(port);
}

/* Polls the pak bits and probes for a rumble pak in a port; returns whether one was found. */
s32 Rumble_Probe(s32 port) {
    Pak_Lock();
    osPfsIsPlug(&gSiMesgQueue, &sPakPlugged);
    Pak_Unlock();
    if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
        Rumble_MotorOff(port);
        sRumblePakFound[port] = TRUE;
        gPakDamaged = FALSE;
        sPakPlugged &= ~(1 << port);
    } else {
        sRumblePakFound[port] = FALSE;
    }
    return Rumble_IsPresent(port);
}

/* Clears the pak bit of a port. */
void Pak_ClearPlugged(s32 port) {
    sPakPlugged &= ~(1 << port);
}

s32 Rumble_MotorInit(s32 port) {
    return osMotorInit(&gSiMesgQueue, &gPfs[port], port);
}

/* Runs osPfsChecker on the pak of a port. */
s32 Pak_Check(s32 port) {
    s32 ret;

    Pak_Lock();
    ret = osPfsChecker(&gPfs[port]);
    Pak_Unlock();
    return ret;
}

/* Repairs the pak of a port, rescans it and looks for the save file again; returns whether
 * it is still damaged. */
s32 Pak_Repair(s32 port) {
    Pak_Lock();
    osPfsChecker(&gPfs[port]);
    Pak_Unlock();
    Pak_Lock();
    Pak_Scan(TRUE);
    Pak_Unlock();
    if (gPakDamaged) {
        return TRUE;
    }
    Pak_FindSaveFile();
    if (gPakDamaged) {
        return TRUE;
    }
    return FALSE;
}

/* Takes the SI lock unless already held. */
void Pak_Lock(void) {
    if (!sPakLockHeld) {
        SiLock_Take();
    }
    sPakLockHeld = TRUE;
}

/* Releases the SI lock if held. */
void Pak_Unlock(void) {
    if (sPakLockHeld == TRUE) {
        SiLock_Release();
    }
    sPakLockHeld = FALSE;
}

static const char D_800014C0[] = "";

/* Writes slot `slot` (`size` bytes) of the file `name` on the Controller Pak of port 0,
 * creating it with room for three slots; returns the bytes written, 0 on failure. */
#ifdef NON_MATCHING
/* Register allocation of the first osPfsFindFile result and the constant 5 differ. */
s32 Pak_WriteFile(char *name, void *buf, s32 size, s32 slot) {
    s32 fileNo;
    s32 ret;

    Pak_Lock();
    Pak_Scan(TRUE);
    ret = osPfsFindFile(&gPfs[0], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name), (u8 *)D_800014C0,
                        &fileNo);
    slot *= size;
    if (ret == PFS_ERR_INVALID) {
        if (osPfsAllocateFile(&gPfs[0], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name),
                              (u8 *)D_800014C0, size * 3, &fileNo) == PFS_ERR_EXIST) {
            fatal_error("file exists");
        }
        if (osPfsFindFile(&gPfs[0], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name), (u8 *)D_800014C0,
                          &fileNo) == PFS_ERR_INVALID) {
            Pak_Unlock();
            return 0;
        }
    }
    ret = osPfsReadWriteFile(&gPfs[0], fileNo, PFS_WRITE, slot, size, buf);
    Pak_Unlock();
    return ret == 0 ? size : 0;
}
#else
INCLUDE_ASM("src/game/core/cont", Pak_WriteFile);
#endif

/* Deletes note `fileNo` of the Controller Pak of port 0 and refreshes its state. */
s32 Pak_DeleteNote(s32 fileNo) {
    Pak_Lock();
    Pak_DecodeName((u8 *)gPakNotes[fileNo].game_name, 16);
    if (osPfsDeleteFile(&gPfs[0], gPakNotes[fileNo].company_code, gPakNotes[fileNo].game_code,
                        (u8 *)gPakNotes[fileNo].game_name, (u8 *)gPakNotes[fileNo].ext_name) != 0) {
        return FALSE;
    }
    gPakNotes[fileNo].game_name[0] = 15;
    gPakNoteErr[fileNo] = osPfsFileState(&gPfs[0], fileNo, &gPakNotes[fileNo]);
    Pak_Unlock();
    return TRUE;
}

/* Reads `size` bytes of the file `name` from the Controller Pak of port 0 (`buf` is filled
 * with '*' first); returns the bytes read, 0 on failure. */
#ifdef NON_MATCHING
/* The result is computed in $s0 instead of $v0. */
s32 Pak_ReadFile(char *name, void *buf, s32 size) {
    s32 fileNo;
    s32 ret;

    Pak_Lock();
    if (osPfsFindFile(&gPfs[0], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name), (u8 *)D_800014C0,
                      &fileNo) == PFS_ERR_INVALID) {
        Pak_Unlock();
        return 0;
    }
    memset((char *)buf, '*', size);
    ret = osPfsReadWriteFile(&gPfs[0], fileNo, PFS_READ, 0, size, buf);
    Pak_Unlock();
    return ret == 0 ? size : 0;
}
#else
INCLUDE_ASM("src/game/core/cont", Pak_ReadFile);
#endif

/* Looks for the "HERCULES" file and sets the pak changed / file missing / inconsistent flags. */
s32 Pak_FindSaveFile(void) {
    s32 fileNo;
    s32 ret;

    Pak_Lock();
    ret = osPfsFindFile(&gPfs[0], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName("HERCULES"), (u8 *)D_800014C0,
                        &fileNo);
    if (ret == PFS_ERR_NEW_PACK) {
        sPakChanged = TRUE;
    } else {
        sPakChanged = FALSE;
    }
    if (ret == PFS_ERR_INVALID) {
        sPakNoSaveFile = TRUE;
    } else {
        sPakNoSaveFile = FALSE;
    }
    if (ret == PFS_ERR_INCONSISTENT) {
        gPakDamaged = TRUE;
    } else {
        gPakDamaged = FALSE;
    }
    Pak_Unlock();
    return TRUE;
}

/* Rescans the Controller Pak of port 0 (initialising it first if `init`): file count, the
 * state of all 16 notes and the free space. Returns 0 if the pak is missing, damaged or new. */
s32 Pak_Scan(s32 init) {
    s32 maxFiles = 16;
    s32 ret;
    s32 i;
    s32 result;

    osPfsIsPlug(&gSiMesgQueue, &sPakPlugged);
    if (init) {
        gPakReady = FALSE;
        ret = osPfsInitPak(&gSiMesgQueue, &gPfs[0], 0);
        if (ret == PFS_ERR_ID_FATAL || ret == PFS_ERR_DEVICE) {
            if (ret == PFS_ERR_ID_FATAL) {
                gPakDamaged = TRUE;
            } else {
                gPakDamaged = FALSE;
            }
            sPakPlugged &= ~1;
            return FALSE;
        }
        gPakDamaged = FALSE;
        gPakReady = TRUE;
    }
    ret = osPfsNumFiles(&gPfs[0], &maxFiles, &sPakFilesUsed);
    if (ret != 0) {
        if (ret == PFS_ERR_NEW_PACK) {
            return FALSE;
        }
    }
    for (i = 0; i < 16; i++) {
        gPakNoteErr[i] = osPfsFileState(&gPfs[0], i, &gPakNotes[i]);
    }
    ret = osPfsFreeBlocks(&gPfs[0], &gPakFreeBytes);
    result = TRUE;
    if (ret != 0) {
        result = ret != PFS_ERR_NEW_PACK;
    }
    return result;
}

/* Converts an ASCII name to Controller Pak characters in sPakNameBuf (lower case as upper
 * case, unknown characters as code 0x30). */
char *Pak_EncodeName(char *src) {
    char *dst = sPakNameBuf;
    char *p;
    u8 c;
    u8 upper;

    do {
        c = *src++;
        if (c == 0) {
            break;
        }
        upper = c;
        if (c >= 'a' && c <= 'z') {
            upper = c - 0x20;
        }
        p = (upper != 0) ? strchr(gPakCharTable, upper) : NULL;
        /* p now holds the output code */
        p = (p != NULL) ? (char *)(p - gPakCharTable + 15) : (char *)0x30;
        *dst++ = (s32)p;
    } while (c != 0);
    return sPakNameBuf;
}

/* Converts up to `len` Controller Pak characters to ASCII in sPakNameBuf. */
#ifdef NON_MATCHING
/* Register allocation of the source pointer and the counter differ. */
char *Pak_DecodeName(u8 *src, s32 len) {
    char *dst = sPakNameBuf;
    s32 i;
    u8 c;

    memset(sPakNameBuf, 0, sizeof(sPakNameBuf));
    for (i = 0; i < len; i++) {
        c = *src++;
        if (c == 0) {
            break;
        }
        *dst++ = (c >= 15 && c < 15 + 51) ? gPakCharTable[c - 15] : 0;
        *dst = '\0';
    }
    return sPakNameBuf;
}
#else
INCLUDE_ASM("src/game/core/cont", Pak_DecodeName);
#endif

/* Free bytes on the Controller Pak of port 0. */
s32 Pak_GetFreeBytes(void) {
    s32 freeBytes = 0;

    SiLock_Take();
    osPfsFreeBlocks(&gPfs[0], &freeBytes);
    SiLock_Release();
    return freeBytes;
}

/* Mempak command 1: 4 rumble pak, 5 Controller Pak, 2 nothing in port 0. */
s32 Mempak_CheckPak(void) {
    s32 result;

    Pak_PollPlugged(0);
    Rumble_Probe(0);
    if (Rumble_IsPresent(0)) {
        result = 4;
    } else if (Pak_IsPlugged(0)) {
        result = 5;
    } else {
        result = 2;
    }
    return result;
}

/* Mempak command 3: saves checkpoint gSaveSlot and checks the save file; 17 if all is well,
 * else 8. */
#ifdef NON_MATCHING
/* The final test of gPakDamaged branches the other way round. */
s32 Mempak_SaveCheckpoint(void) {
    if (!gPakDamaged) {
        Save_WriteSlot(gSaveSlot);
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
        Pak_FindSaveFile();
        if (sPakChanged) {
            return 8;
        }
        if (sPakNoSaveFile) {
            return 8;
        }
        if (!gPakDamaged) {
            return 17;
        }
    }
    return 8;
}
#else
INCLUDE_ASM("src/game/core/cont", Mempak_SaveCheckpoint);
#endif

/* Mempak command 5: checks port 0 for a usable Controller Pak and the save file. */
s32 Mempak_CheckSave(void) {
    s32 result = 0;
    s32 ok;

    if (Rumble_Probe(0)) {
        gPakDamaged = FALSE;
        result = 4;
    } else if (!Pak_PollPlugged(0)) {
        gPakDamaged = FALSE;
        result = 2;
    } else if (gPakDamaged) {
        result = sPakRepairTried ? 10 : 8;
    } else if (!gPakReady) {
        result = 5;
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
    } else {
        Pak_FindSaveFile();
        Pak_Lock();
        ok = Pak_Scan(sPakChanged | sPakNoSaveFile | gPakDamaged);
        Pak_Unlock();
        if (sPakNoSaveFile) {
            if (gPakFreeBytes / 256 < 16 || sPakFilesUsed == 16) {
                result = 13;
            } else {
                result = 12;
            }
        } else if (sPakChanged) {
            result = 11;
        } else if (ok) {
            result = 3;
        }
    }
    return result;
}

/* Mempak command 7: 14 if a rumble pak is in port 0, else 6. */
s32 Mempak_CheckRumble(void) {
    s32 result;

    if (Rumble_Probe(0)) {
        sPakRepairTried = FALSE;
        result = 14;
    } else {
        result = 6;
    }
    return result;
}

/* Mempak command 9: repairs the Controller Pak of port 0 (10 if still damaged, else 5). */
s32 Mempak_Repair(void) {
    s32 ok;

    if (Pak_Repair(0)) {
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
        Pak_ClearPlugged(0);
        sPakRepairTried = TRUE;
        return 10;
    }
    Pak_Lock();
    ok = Pak_Scan(TRUE);
    Pak_Unlock();
    if (ok) {
        sPakRepairTried = TRUE;
    } else {
        sPakRepairTried = FALSE;
    }
    return 5;
}

/* Mempak command 15. */
s32 Mempak_ClearDamaged(void) {
    gPakDamaged = FALSE;
    return 5;
}

/* Mempak command 16. */
s32 Mempak_ClearFlags(void) {
    sPakRepairTried = FALSE;
    gPakDamaged = FALSE;
    return 14;
}

/* Mempak command 20 ("KillPak"): forgets the pak in port 0. */
s32 Mempak_KillPak(s32 cmd) {
    Pak_ClearPlugged(0);
    if (cmd != 20) {
        fatal_error("Bad KillPak command:%d\n", cmd);
    }
    return 2;
}

/* Mempak command 101: probes for a rumble pak in a port; returns whether one was found. */
s32 Rumble_Reinit(s32 port) {
    s32 found = FALSE;

    if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
        Rumble_MotorOff(port);
        sRumblePakFound[port] = TRUE;
        gPakDamaged = FALSE;
        found = TRUE;
    }
    return found;
}
