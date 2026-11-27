#include "common.h"
#include "src/game/cont.h"
#include "src/game/dialog.h"
#include "src/game/main.h"
#include "src/game/save.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "types/unknown.h"

/* Controller Pak file identity: company "60", game "NHCE" (PAL "NHCP"). */
#define PAK_COMPANY_CODE 0x3630
#if defined(VERSION_PAL)
#define PAK_GAME_CODE 0x4E484350
#else
#define PAK_GAME_CODE 0x4E484345
#endif

extern s32 D_800AE004[MAXCONTROLLERS]; /* rumble pak found, per port */
extern s32 D_800AE014[MAXCONTROLLERS];
extern s32 D_800AE024;      /* Controller Pak damaged or inconsistent */
extern s32 D_800AE028;      /* Controller Pak initialised */
extern s32 D_800AE02C;      /* SI lock queue created */
extern s32 D_800AE030;      /* frame of the last rumble pak probe */
extern s32 D_800AE03C;      /* Controller Pak: files used */
extern s32 D_800AE040;      /* Controller Pak: free bytes */
extern s32 D_800AE044;      /* Controller Pak changed */
extern s32 D_800AE048;      /* save file not found */
extern s32 D_800AE04C;      /* SI lock held by the Controller Pak functions */
extern char gPakCharTable[];   /* Controller Pak characters from code 15 on */
extern s32 D_800AE084;

extern OSMesg D_801011A0[];       /* motor command queue buffer */
extern OSThread D_801011B0;       /* motor thread */
extern u8 D_80101360[0x2000];     /* motor thread stack */
extern OSContStatus D_80103360[MAXCONTROLLERS];
extern OSMesg D_80103370[4];
extern u8 D_80103390;             /* Controller Pak plugged, bit per port */
extern OSMesgQueue gSiMesgQueue;    /* SI events */
extern u32 D_801033B0;            /* buttons held last frame */
extern char D_801033D0[0x100];    /* file name conversion buffer */
extern u8 D_80103510;             /* controller connected, bit per port */
extern OSMesgQueue D_80103518;    /* SI lock (one message = free) */
extern OSPfs gPfs[MAXCONTROLLERS];
extern Unk_801038F0 D_801038F0;   /* motor command */
extern OSMesg D_801038FC;
extern OSMesgQueue D_80103900;    /* motor commands */
extern OSContPad D_80103928[MAXCONTROLLERS];

extern s32 D_800C8190;            /* checkpoint slot */
extern s32 D_80146064;

/* Creates the SI lock queue, free. */
void SiLock_Init(void) {
    D_800AE02C = TRUE;
    osCreateMesgQueue(&D_80103518, D_80103370, 4);
    osSendMesg(&D_80103518, NULL, OS_MESG_NOBLOCK);
}

/* Takes the SI lock (blocking). */
void SiLock_Take(void) {
    OSMesg msg;

    if (!D_800AE02C) {
        SiLock_Init();
    }
    osRecvMesg(&D_80103518, &msg, OS_MESG_BLOCK);
}

/* Releases the SI lock. */
void SiLock_Release(void) {
    osSendMesg(&D_80103518, NULL, OS_MESG_NOBLOCK);
}

/* Motor thread: starts or stops the rumble pak motor of a port on each command. */
void Rumble_MotorThread(void *arg) {
    Unk_801038F0 *msg;
    s32 start;
    s32 port;

    while (TRUE) {
        osRecvMesg(&D_80103900, (OSMesg *)&msg, OS_MESG_BLOCK);
        SiLock_Take();
        start = msg->start;
        port = msg->port;
        switch (start) {
            case 1:
                if (D_800AE004[port] && osMotorStart(&gPfs[port]) == 0) {
                    D_80103918[port] = TRUE;
                }
                break;
            case 0:
                if (D_800AE004[port]) {
                    osMotorInit(&gSiMesgQueue, &gPfs[port], port);
                    if (osMotorStop(&gPfs[port]) == 0) {
                        D_80103918[port] = FALSE;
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
    if (D_800BDE08 - D_800AE030 > 300) {
        D_800AE030 = D_800BDE08;
        Rumble_Probe(port);
        if (D_800AE004[port] != 1) {
            gDialogVars.unk_9C = 101;
        }
    }
    if (D_800AE004[port] == 1) {
        D_801038F0.start = 1;
        D_801038F0.port = port;
        osSendMesg(&D_80103900, &D_801038F0, OS_MESG_BLOCK);
    }
}

/* Stops the motor of a port. */
void Rumble_MotorOff(s32 port) {
    D_801038F0.start = 0;
    D_801038F0.port = port;
    osSendMesg(&D_80103900, &D_801038F0, OS_MESG_BLOCK);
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
    osContGetReadData(D_80103928);
    if (D_80103510 & 1) {
        u32 *prev;

        buttons = D_80103928[0].button;
        prev = &D_801033B0;
        gContHeld = buttons;
        gContStickX[0] = D_80103928[0].stick_x;
        gContStickY[0] = D_80103928[0].stick_y;
        gContPressed[0] = (buttons ^ *prev) & buttons;
        *prev = buttons;
    }
    if (gContPressed[0] & Z_TRIG) {
        D_80146064 = TRUE;
    }
    return D_80103510;
}

/* Initialises the controllers, the motor thread and the Controller Pak of port 0. */
void Cont_Init(void) {
    osCreateMesgQueue(&gSiMesgQueue, &D_801038FC, 1);
    osSetEventMesg(OS_EVENT_SI, &gSiMesgQueue, (OSMesg)1);
    osCreateMesgQueue(&D_80103900, D_801011A0, 1);
    osCreateThread(&D_801011B0, 8, Rumble_MotorThread, NULL, D_80101360 + sizeof(D_80101360), 15);
    osStartThread(&D_801011B0);
    osContInit(&gSiMesgQueue, &D_80103510, D_80103360);
    osPfsIsPlug(&gSiMesgQueue, &D_80103390);
    D_800AE028 = FALSE;
    Pak_Identify();
}

/* Identifies the pak in port 0: 0 none, 1 Controller Pak, 2 rumble pak, 3 damaged pak. */
s32 Pak_Identify(void) {
    s32 port = 0;
    s32 result = 0;
    s32 ret;

    D_800AE004[port] = FALSE;
    D_80103918[port] = FALSE;
    D_800AE014[port] = 0;
    if (D_80103390 & (1 << port)) {
        ret = osPfsInitPak(&gSiMesgQueue, &gPfs[port], port);
        if (ret == PFS_ERR_ID_FATAL || ret == PFS_ERR_DEVICE) {
            if (ret == PFS_ERR_ID_FATAL) {
                D_800AE024 = TRUE;
                result = 3;
            } else {
                D_800AE024 = FALSE;
            }
            D_80103390 &= ~(1 << port);
            if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
                result = 2;
                Rumble_MotorOff(port);
                D_800AE004[port] = TRUE;
                D_800AE024 = FALSE;
            }
            return result;
        }
        D_800AE028 = result = 1;
    }
    return result;
}

/* Rescans the Controller Pak and returns the number of files used. */
s32 Pak_GetFilesUsed(s32 init) {
    Pak_Scan(init);
    return D_800AE03C;
}

/* Controller connected in a port. */
s32 Cont_IsConnected(s32 port) {
    return D_80103510 & (1 << port);
}

/* Controller Pak plugged in a port. */
s32 Pak_IsPlugged(s32 port) {
    return D_80103390 & (1 << port);
}

/* Rumble pak found in a port. */
s32 Rumble_IsPresent(s32 port) {
    return D_800AE004[port];
}

/* Polls the pak bits and returns whether a pak is plugged in a port. */
s32 Pak_PollPlugged(s32 port) {
    Pak_Lock();
    osPfsIsPlug(&gSiMesgQueue, &D_80103390);
    Pak_Unlock();
    return Pak_IsPlugged(port);
}

/* Polls the pak bits and probes for a rumble pak in a port; returns whether one was found. */
s32 Rumble_Probe(s32 port) {
    Pak_Lock();
    osPfsIsPlug(&gSiMesgQueue, &D_80103390);
    Pak_Unlock();
    if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
        Rumble_MotorOff(port);
        D_800AE004[port] = TRUE;
        D_800AE024 = FALSE;
        D_80103390 &= ~(1 << port);
    } else {
        D_800AE004[port] = FALSE;
    }
    return Rumble_IsPresent(port);
}

/* Clears the pak bit of a port. */
void Pak_ClearPlugged(s32 port) {
    D_80103390 &= ~(1 << port);
}

s32 func_8001DAA4(s32 port) {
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
    if (D_800AE024) {
        return TRUE;
    }
    Pak_FindSaveFile();
    if (D_800AE024) {
        return TRUE;
    }
    return FALSE;
}

/* Takes the SI lock unless already held. */
void Pak_Lock(void) {
    if (!D_800AE04C) {
        SiLock_Take();
    }
    D_800AE04C = TRUE;
}

/* Releases the SI lock if held. */
void Pak_Unlock(void) {
    if (D_800AE04C == TRUE) {
        SiLock_Release();
    }
    D_800AE04C = FALSE;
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
INCLUDE_ASM("src/game/cont", Pak_WriteFile);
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
INCLUDE_ASM("src/game/cont", Pak_ReadFile);
#endif

/* Looks for the "HERCULES" file and sets the pak changed / file missing / inconsistent flags. */
s32 Pak_FindSaveFile(void) {
    s32 fileNo;
    s32 ret;

    Pak_Lock();
    ret = osPfsFindFile(&gPfs[0], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName("HERCULES"), (u8 *)D_800014C0,
                        &fileNo);
    if (ret == PFS_ERR_NEW_PACK) {
        D_800AE044 = TRUE;
    } else {
        D_800AE044 = FALSE;
    }
    if (ret == PFS_ERR_INVALID) {
        D_800AE048 = TRUE;
    } else {
        D_800AE048 = FALSE;
    }
    if (ret == PFS_ERR_INCONSISTENT) {
        D_800AE024 = TRUE;
    } else {
        D_800AE024 = FALSE;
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

    osPfsIsPlug(&gSiMesgQueue, &D_80103390);
    if (init) {
        D_800AE028 = FALSE;
        ret = osPfsInitPak(&gSiMesgQueue, &gPfs[0], 0);
        if (ret == PFS_ERR_ID_FATAL || ret == PFS_ERR_DEVICE) {
            if (ret == PFS_ERR_ID_FATAL) {
                D_800AE024 = TRUE;
            } else {
                D_800AE024 = FALSE;
            }
            D_80103390 &= ~1;
            return FALSE;
        }
        D_800AE024 = FALSE;
        D_800AE028 = TRUE;
    }
    ret = osPfsNumFiles(&gPfs[0], &maxFiles, &D_800AE03C);
    if (ret != 0) {
        if (ret == PFS_ERR_NEW_PACK) {
            return FALSE;
        }
    }
    for (i = 0; i < 16; i++) {
        gPakNoteErr[i] = osPfsFileState(&gPfs[0], i, &gPakNotes[i]);
    }
    ret = osPfsFreeBlocks(&gPfs[0], &D_800AE040);
    result = TRUE;
    if (ret != 0) {
        result = ret != PFS_ERR_NEW_PACK;
    }
    return result;
}

/* Converts an ASCII name to Controller Pak characters in D_801033D0 (lower case as upper
 * case, unknown characters as code 0x30). */
#ifdef NON_MATCHING
/* Loop layout and the destination pointer copy differ. */
char *Pak_EncodeName(char *src) {
    char *dst = D_801033D0;
    char *p;
    u8 c;
    u8 upper;

    while ((c = *src++) != 0) {
        upper = c;
        if (c >= 'a' && c <= 'z') {
            upper = c - 0x20;
        }
        p = (upper != 0) ? strchr(gPakCharTable, upper) : NULL;
        *dst++ = (p != NULL) ? p - gPakCharTable + 15 : 0x30;
    }
    return D_801033D0;
}
#else
INCLUDE_ASM("src/game/cont", Pak_EncodeName);
#endif

/* Converts up to `len` Controller Pak characters to ASCII in D_801033D0. */
#ifdef NON_MATCHING
/* Register allocation of the source pointer and the counter differ. */
char *Pak_DecodeName(u8 *src, s32 len) {
    char *dst = D_801033D0;
    s32 i;
    u8 c;

    memset(D_801033D0, 0, sizeof(D_801033D0));
    for (i = 0; i < len; i++) {
        c = *src++;
        if (c == 0) {
            break;
        }
        *dst++ = (c >= 15 && c < 15 + 51) ? gPakCharTable[c - 15] : 0;
        *dst = '\0';
    }
    return D_801033D0;
}
#else
INCLUDE_ASM("src/game/cont", Pak_DecodeName);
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
s32 func_8001E378(void) {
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

/* Mempak command 3: saves checkpoint D_800C8190 and checks the save file; 17 if all is well,
 * else 8. */
#ifdef NON_MATCHING
/* The final test of D_800AE024 branches the other way round. */
s32 Mempak_SaveCheckpoint(void) {
    if (!D_800AE024) {
        Save_WriteSlot(D_800C8190);
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
        Pak_FindSaveFile();
        if (D_800AE044) {
            return 8;
        }
        if (D_800AE048) {
            return 8;
        }
        if (!D_800AE024) {
            return 17;
        }
    }
    return 8;
}
#else
INCLUDE_ASM("src/game/cont", Mempak_SaveCheckpoint);
#endif

/* Mempak command 5: checks port 0 for a usable Controller Pak and the save file. */
s32 func_8001E454(void) {
    s32 result = 0;
    s32 ok;

    if (Rumble_Probe(0)) {
        D_800AE024 = FALSE;
        result = 4;
    } else if (!Pak_PollPlugged(0)) {
        D_800AE024 = FALSE;
        result = 2;
    } else if (D_800AE024) {
        result = D_800AE084 ? 10 : 8;
    } else if (!D_800AE028) {
        result = 5;
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
    } else {
        Pak_FindSaveFile();
        Pak_Lock();
        ok = Pak_Scan(D_800AE044 | D_800AE048 | D_800AE024);
        Pak_Unlock();
        if (D_800AE048) {
            if (D_800AE040 / 256 < 16 || D_800AE03C == 16) {
                result = 13;
            } else {
                result = 12;
            }
        } else if (D_800AE044) {
            result = 11;
        } else if (ok) {
            result = 3;
        }
    }
    return result;
}

/* Mempak command 7: 14 if a rumble pak is in port 0, else 6. */
s32 func_8001E5C8(void) {
    s32 result;

    if (Rumble_Probe(0)) {
        D_800AE084 = FALSE;
        result = 14;
    } else {
        result = 6;
    }
    return result;
}

/* Mempak command 9: repairs the Controller Pak of port 0 (10 if still damaged, else 5). */
s32 func_8001E604(void) {
    s32 ok;

    if (Pak_Repair(0)) {
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
        Pak_ClearPlugged(0);
        D_800AE084 = TRUE;
        return 10;
    }
    Pak_Lock();
    ok = Pak_Scan(TRUE);
    Pak_Unlock();
    if (ok) {
        D_800AE084 = TRUE;
    } else {
        D_800AE084 = FALSE;
    }
    return 5;
}

/* Mempak command 15. */
s32 func_8001E6A4(void) {
    D_800AE024 = FALSE;
    return 5;
}

/* Mempak command 16. */
s32 func_8001E6B4(void) {
    D_800AE084 = FALSE;
    D_800AE024 = FALSE;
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
        D_800AE004[port] = TRUE;
        D_800AE024 = FALSE;
        found = TRUE;
    }
    return found;
}
