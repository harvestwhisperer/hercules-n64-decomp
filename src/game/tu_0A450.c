#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/camera.h"
#include "src/game/collision.h"
#include "src/game/cont.h"
#include "src/game/dialog.h"
#include "src/game/draw2d.h"
#include "src/game/fade.h"
#include "src/game/heap.h"
#include "src/game/level.h"
#include "src/game/main.h"
#include "src/game/mnem.h"
#include "src/game/model.h"
#include "src/game/mojo.h"
#include "src/game/object.h"
#include "src/game/pause.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/rumble.h"
#include "src/game/serena.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/tu_56610.h"
#include "src/game/tu_66480.h"
#include "src/game/iolaus.h"
#include "src/game/hercules.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"

/* Resource IDs: the prototypes' archive lacks two entries before ID 2006, PAL numbers its own. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#elif defined(VERSION_P1999)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#elif defined(VERSION_P2000)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#else
#define RES(us, pal) (us)
#endif

/* Slots of gIconTable (resource IDs: an image, then its TLUT). PAL inserts two slots at 78. */
#define SLOT_HUD_ITEM 13 /* icon of the current item, 0 = load it again */
#if defined(VERSION_PAL)
#define SLOT_GAME_OVER 84
#else
#define SLOT_GAME_OVER 82 /* 320x31 picture shown once the screen has faded out */
#endif

extern Unk_800B549C gLevelTable[64];  /* by area */
extern s32 D_800B5410;                /* lowest point of the level (func_8000C0A0) */
extern s32 D_801460D4;                /* hides the elemental item counts in the HUD */
extern s32 D_801460F0;
extern s32 D_80146100;
extern s32 D_80151818;                /* trigger whose timer the HUD shows */
extern s32 D_8015181C;
extern s32 D_8015186C;
extern s32 D_80151F00;                /* that timer (frames) */
extern s32 D_800A868C;                /* gauge drain step (func_8000BF78) */
extern s32 gLevelBoundsMin[3];             /* level bounding box minimum */
extern s32 gLevelBoundsMax[3];             /* level bounding box maximum */
extern s32 D_800F2F10[][3];           /* model slot bounding box maximum */
extern s32 D_800F4BE8[][3];           /* model slot bounding box minimum */
extern Object *D_800BC970;            /* player switch (Player_Switch): old player, */
extern Object *D_800BC974;            /* new player, */
extern f32 D_800BC980[3];             /* their positions, */
extern f32 D_800BC990[3];
extern s32 D_800BC99C;                /* their types */
extern s32 D_800BC9A0;
extern s32 D_800BC9A4;                /* and headings */
extern s32 D_800BC9A8;
extern s32 D_801460E8;
extern s32 D_80146070;                /* stick angle */
extern s32 D_800A8690;                /* frames since a back attack */
extern s32 D_800A8694[4];             /* frames since the stick was in each quadrant */
extern Object *D_800BC9B0;            /* item shown on pickup (func_8000DB80) */
extern s32 D_800A86A4;                /* warp-in point of the door being used */
extern s32 D_800A86A8;                /* fade state the door waits for */
extern s32 D_80145EEC;
extern s32 D_800BDD5C[9];
extern s32 D_800A86AC;                /* slide reached flat ground (Player_Slide) */
extern s32 D_800A86B0;                /* slide: stick left its quadrant */
extern s32 D_800A86B4;                /* slide: stick angle at the start */
extern s32 D_800A86B8;                /* slide: stick strength at the start */
extern s32 D_800BC9AC;                /* slide: stick quadrant at the start */
extern s32 D_800A86BC;                /* game over frames */

/* Busy-waits by computing 100000 integer square roots. */
void DelayLoop(void) {
    s32 i;

    for (i = 0; i < 100000; i++) {
        isqrt(i);
    }
}

/* Per-frame function of the dinar effect: while unk_7C coins are left to drop, plays sound
 * unk_80 each time func_8007E1C0 moves it out of state 0x17. */
void func_8000989C(Object *obj) {
    s32 state = obj->unk_3C;

    if (state != 0x17) {
        func_8007E1C0(obj);
    } else if (obj->unk_7C != 0) {
        func_8007E1C0(obj);
        if (obj->unk_3C != state) {
            obj->unk_7C--;
            Audio_PlaySfxAt(obj->unk_80, 0, 5000.0f, obj->unk_FC, 0);
        }
    }
}

/* Creates the dinar effect object D_800BCCE8. */
void func_8000992C(void) {
    Object *obj = func_800267EC();

    obj->type = 0xB;
    obj->priority = 13;
    obj->unk_170 = func_8000989C;
    obj->update = Obj_NoOp;
    obj->unk_1C = gIconTable[23];
    obj->unk_3C = 0x17;
    obj->unk_40 = 0x17;
    obj->unk_44 = 0x1A;
    D_800BCCE8 = obj;
    obj->unk_48 = 0;
    obj->unk_4C.w = 1;
    obj->unk_7C = 0;
}

/* Loads the resources kept for the whole game: shared models and images, the HUD pictures,
 * and creates the dinar effect. */
void Game_LoadSharedResources(void) {
    gIconTable[27] = Resource_Load(RES(0x7A0, 0x781));
    func_8001B018(0x4E, RES(0x80A, 0x7EA), 0, 0);
    func_8001B018(0x4F, RES(0x80B, 0x7EB), 0, 0);
    func_8001B018(0x50, RES(0x80C, 0x7EC), 0, 0);
    func_8001B018(0x51, RES(0x80D, 0x7ED), 0, 0);
    func_8001B018(0x52, RES(0x807, 0x7E7), 0, 0);
    func_8001B018(0x5D, RES(0x4DB, 0x4BD), 0, 0);
    func_8001B018(0x5E, RES(0x470, 0x452), 0, 0);
    func_8001B018(0x5F, RES(0x5D9, 0x5BA), 0, 0);
    func_8001B018(0x60, RES(0x1D4, 0x1D6), 0, 0);
    func_8001B018(0x61, RES(0x4CD, 0x4AF), 0, 0);
    func_8001B018(0x62, RES(0x748, 0x729), 0, 0);
    func_8001B068(0x63, RES(0x7F7, 0x7D7), 0, 0, 0, 1);
    func_8001B068(0x64, RES(0x7F8, 0x7D8), 0, 0, 0, 1);
    func_8001B018(0x4D, RES(0x224, 0x225), 0, 0);
    func_8001B018(0x53, RES(0x6BB, 0x69C), 0, 0);
    func_8001B018(0x54, RES(0x6BD, 0x69E), 0, 0);
    func_8001B018(0x55, RES(0x6B9, 0x69A), 0, 0);
    func_8001B018(0x56, RES(0x6BA, 0x69B), 0, 0);
    func_8001B018(0x57, RES(0x6B8, 0x699), 0, 0);
    func_8001B018(0x58, RES(0x5B4, 0x595), 0, 0);
    D_800BD2BC = Resource_Load(RES(0x87E, 0x85E));
    D_800BD29C = Resource_Load(RES(0x876, 0x856));
    D_800BD2A0 = Resource_Load(RES(0x877, 0x857));
    D_800BD2A4 = Resource_Load(RES(0x878, 0x858));
    D_800BD2A8 = Resource_Load(RES(0x879, 0x859));
    D_800BD2AC = Resource_Load(RES(0x87A, 0x85A));
    D_800BD2B0 = Resource_Load(RES(0x87B, 0x85B));
    D_800BD2B4 = Resource_Load(RES(0x87C, 0x85C));
    D_800BD2B8 = Resource_Load(RES(0x87D, 0x85D));
    D_800BD2C0 = Resource_Load(RES(0x7CC, 0x7AC));
    D_800BD2C4 = Resource_Load(RES(0x7CD, 0x7AD));
    D_800BD2C8 = Resource_Load(RES(0x7CE, 0x7AE));
    D_800BD2CC = Resource_Load(RES(0x7CF, 0x7AF));
    D_800BD24C = Resource_Load(RES(0x4B9, 0x49B));
    D_800BD250 = Resource_Load(RES(0x4BA, 0x49C));
    D_800BD254 = Resource_Load(RES(0x4BB, 0x49D));
    D_800BD258 = Resource_Load(RES(0x4BC, 0x49E));
    D_800BD22C = Resource_Load(RES(0x509, 0x4EB));
    D_800BD230 = Resource_Load(RES(0x50A, 0x4EC));
    D_800BD234 = Resource_Load(RES(0x50B, 0x4ED));
    D_800BD238 = Resource_Load(RES(0x50C, 0x4EE));
    D_800BD23C = Resource_Load(RES(0x50D, 0x4EF));
    D_800BD240 = Resource_Load(RES(0x50E, 0x4F0));
    D_800BD244 = Resource_Load(RES(0x50F, 0x4F1));
    D_800BD248 = Resource_Load(RES(0x510, 0x4F2));
    D_800BD25C = Resource_Load(RES(0x38C, 0x36E));
    D_800BD260 = Resource_Load(RES(0x38D, 0x36F));
    D_800BD264 = Resource_Load(RES(0x38E, 0x370));
    D_800BD268 = Resource_Load(RES(0x38F, 0x371));
    D_800BD26C = Resource_Load(RES(0x390, 0x372));
    D_800BD270 = Resource_Load(RES(0x391, 0x373));
    D_800BD274 = Resource_Load(RES(0x392, 0x374));
    D_800BD278 = Resource_Load(RES(0x393, 0x375));
    D_800BD27C = Resource_Load(RES(0x394, 0x376));
    D_800BD280 = Resource_Load(RES(0x395, 0x377));
    D_800BD284 = Resource_Load(RES(0x396, 0x378));
    D_800BD288 = Resource_Load(RES(0x397, 0x379));
    D_800BD28C = Resource_Load(RES(0x398, 0x37A));
    D_800BD290 = Resource_Load(RES(0x399, 0x37B));
    D_800BD294 = Resource_Load(RES(0x39A, 0x37C));
    D_800BD298 = Resource_Load(RES(0x39B, 0x37D));
    func_8003F874(0);
    Resource_LoadModel(0x3A, RES(0x203, 0x205));
    Resource_LoadModel(0x3B, RES(0x204, 0x206));
    func_8003F874(1);
    Resource_LoadSka(7, RES(0x206, 0x208), 0);
    Resource_LoadSka(8, RES(0x205, 0x207), 0);
    func_8000CAC8();
    SetAllocTag(0);
    func_8000992C();
    func_8000CBF8();
}

/* Picks the player type for an area: playerType -1 gives the area's default; otherwise areas
 * 8, 9, 0x15 and 0x2A turn type 1/3 into 2/4, the others turn 2/4 into 1/3. */
/* NON_MATCHING: the cases share fewer blocks than in the ROM (cross-jumping) */
#ifdef NON_MATCHING
void Area_SelectPlayerType(s32 area, s32 playerType) {
    s32 type;

    if (playerType == -1) {
        switch (area) {
            case 0x14:
            case 0x33:
                type = 5;
                break;
            case 9:
            case 0x15:
            case 0x2A:
                type = 2;
                break;
            case 8:
                type = 4;
                break;
            default:
                type = 1;
                break;
            case 3:
            case 4:
                type = 3;
                break;
        }
    } else {
        switch (area) {
            case 8:
            case 9:
            case 0x15:
            case 0x2A:
                if (playerType == 1) {
                    type = 2;
                } else if (playerType == 3) {
                    type = 4;
                } else {
                    return;
                }
                break;
            default:
                if (playerType == 2) {
                    type = 1;
                } else if (playerType == 4) {
                    type = 3;
                } else {
                    return;
                }
                break;
        }
    }
    gDialogVars.unk_68 = type;
    D_800BCCB8 = type;
}
#else
INCLUDE_ASM("src/game/tu_0A450", Area_SelectPlayerType);
#endif

/* Enters an area: keeps the current player's health by player type, frees the menu resources,
 * creates the player of type D_800BCCB8, loads the level and its scripts, and with `atStart`
 * puts the player on the start camera's path. */
void Area_Enter(s32 area, s32 atStart) {
    s32 i;
    s32 health;
    Object *player;
    Object *cam;

    Rumble_SendCmd(5, 0);
    Rumble_StopNow(0);
    Audio_MuteSfxNow();
    Audio_SendCmd(4, 0);
    if (D_800BD2D0 != NULL) {
        switch (D_800BD2D0->unk_10) {
            case 1:
            case 2:
                D_800BD450[0] = D_800BD2D0->unk_B4;
                break;
            case 3:
            case 4:
                D_800BD450[1] = D_800BD2D0->unk_B4;
                break;
            case 5:
                D_800BD450[2] = D_800BD2D0->unk_B4;
                break;
        }
    } else {
        D_800BD450[0] = 2000;
        D_800BD450[1] = 1500;
        D_800BD450[2] = 1500;
    }
    for (i = 0; i < 40; i++) {
        Resource_Free(gMenuResIds[i]);
    }
    func_8000F0D8();
    func_8000F264();
    D_800BCC58 = area;
    func_8000F208();
    Area_MakeDialogNames(D_800BCC58);
    switch (D_800BCCB8) {
        case 1:
        case 2:
            Hercules_LoadPlayer(D_800BCCB8);
            player = Hercules_Create(D_800BCCB8);
            health = D_800BD450[0];
            D_800BD2D0 = player;
            player->unk_B4 = health;
            break;
        case 3:
        case 4:
            Iolaus_LoadPlayer(D_800BCCB8);
            player = Iolaus_Create(D_800BCCB8);
            health = D_800BD450[1];
            D_800BD2D0 = player;
            player->unk_B4 = health;
            break;
        case 5:
            Serena_LoadPlayer();
            player = Serena_Create();
            health = D_800BD450[2];
            D_800BD2D0 = player;
            player->unk_B4 = health;
            break;
        default:
            fatal_error("Unknown player type:%d\n", D_800BCCB8);
            break;
    }
    SetAllocTag(area + 0x11);
    Level_SetupEnvironment(area, 0);
    Mojo_LoadLevel(gLevelTable[area].mojoId, gLevelTable[area].texBankId, 0);
    Level_InitScripts(area);
    func_80055A10(area);
    if (D_800BCCB8 == 5) {
        ModifyCamera(5);
    } else {
        ModifyCamera(0);
    }
    if (atStart) {
        for (i = 0; i < gGenObjCameraCount; i++) {
            if (gGenObjCameras[i]->unk_2C != -1) {
                continue;
            }
            if (gGenObjCameras[i]->unk_38 > 0) {
                switch (D_800BD2D0->unk_10) {
                    case 1:
                    case 2:
                        D_800BD2D0->unk_5C = 0;
                        D_800BD2D0->unk_60 = gGenObjCameras[i]->unk_38 - 1;
                        D_800BD2D0->unk_170 = Hercules_WalkPath;
                        break;
                    case 3:
                    case 4:
                        D_800BD2D0->unk_8C = 0;
                        D_800BD2D0->unk_5C = gGenObjCameras[i]->unk_38 - 1;
                        D_800BD2D0->unk_170 = Iolaus_WalkPath;
                        break;
                    case 5:
                        D_800BD2D0->unk_8C = 0;
                        D_800BD2D0->unk_5C = gGenObjCameras[i]->unk_38 - 1;
                        D_800BD2D0->unk_170 = Serena_WalkPath;
                        break;
                }
            }
            cam = gGenObjCameras[i];
            switch (cam->unk_30) {
                case 0:
                    Camera_SetMode(gCamera, 12, 0);
                    break;
                case 1:
                    D_800BCCA4 = cam;
                    D_800BDD20 = D_800BD2D0;
                    gCamera->unk_2C = (s32)D_800BD2D0;
                    gCamera->unk_80 = (s32)cam;
                    gCamera->unk_34 = 0;
                    Camera_SetMode(gCamera, 10, 0);
                    break;
            }
            break;
        }
        if (D_800BCCA4 == NULL) {
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, 2, 1);
        } else {
            D_800BDD50 = 0;
        }
    }
    if (area != 0x2C) {
        Audio_SetMusicFade(D_800BDA1C);
        Audio_SetSfxFade(D_800C7FA0);
    }
    Ambient_InitArea(area);
    SetAllocTag(1);
#if defined(VERSION_PAL)
    D_801525A4 = malloc(0x208B0);
#else
    D_801525A4 = malloc(0x1D9C0);
#endif
    D_800BD36C = D_800BD2D0;
    D_800BD350 = &gCamera->type;
    Audio_RestoreSfxVolumeNow();
    func_800243E0(area);
}

/* Starts a new game: frees the menu resources, creates the pause object, loads the shared
 * resources, resets items and collision state, and enters area 0x2C as player type 1. */
void Game_Start(void) {
    s32 unused[8];
    s32 i;
    Object *obj;

    for (i = 0; i < 40; i++) {
        Resource_Free(gMenuResIds[i]);
    }
    SetAllocTag(0);
    D_800A9310 = 1;
    obj = Obj_Create(8, 0, 0, 0);
    obj->unk_170 = Pause_Update;
    obj->unk_20 = 18;
    gPauseScreen = 0;
    Game_LoadSharedResources();
    Items_Reset();
    SetAllocTag(0);
    gFloorNormal[0] = 0.0f;
    gFloorNormal[1] = 0.0f;
    gFloorNormal[2] = 0.0f;
    gWallNormal[0] = 0.0f;
    gWallNormal[1] = 0.0f;
    gWallNormal[2] = 0.0f;
    D_800C818C = 0;
    D_800BDA30 = 0;
    Hud_Create();
    gDialogObj = Dialog_CreateObject();
    gDialogVars.unk_68 = 1;
    D_800BCCB8 = 1;
    Area_Enter(0x2C, 1);
    D_800B5410 = 0;
    SetAllocTag(1);
}

/* Destroys every object of type 0 and frees the resources of tag 0. */
void func_8000A548(void) {
    Obj_DestroyType(0);
    Resource_FreeTag(0);
}

/* Draws a horizontal bar filled to `fraction` inside its frame image: the small red bar
 * (frame gIconTable[1]) with `small`, else the green one (frame gIconTable[0]). */
void Hud_DrawHealthBar(s32 x, s32 y, f32 fraction, s32 small, s32 alpha) {
    u8 red[4] = { 200, 0, 0, alpha };
    u8 green[4] = { 0x3E, 0xB1, 0x16, alpha };
    u8 white[4] = { 255, 255, 255, alpha };
    s32 length = 66;
    s32 frame;

    if (small) {
        DrawScreenRect(x + 8, y + 2, x + (s32)(fraction * length) + 8, y + 7, 3, red);
        frame = gIconTable[1];
    } else {
        DrawScreenRect(x + 8, y + 5, x + (s32)(fraction * length) + 8, y + 10, 3, green);
        frame = gIconTable[0];
    }
    DrawImage(rsc_get_data(frame), x, y, 1, 0, 0, 0, white);
}

/* Creates the enemy health bar object D_800BD348. */
void EnemyHealthBar_Create(void) {
    Object *obj = Obj_Create(1, 0, 0, 0);

    obj->unk_18 = 255;
    obj->priority = 13;
    obj->update = Obj_NoOp;
    obj->unk_170 = Obj_NoOp;
    obj->unk_1C = gIconTable[1];
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = 0;
    obj->unk_64 = 0;
    D_800BD348 = obj;
}

INCLUDE_RODATA("src/game/tu_0A450", D_80000594);

/* Draws a vertical bar filled to `fraction` inside the frame gIconTable[2]: green while the
 * player charges (animation 0x15E/0x15F with unk_50 == 1), else blue; orange behind it in
 * animation 0x15D. */
void func_8000A724(s32 x, s32 y, f32 fraction) {
    u8 blue[4] = { 0x00, 0x64, 0xC8, 0xFF };
    u8 orange[4] = { 0xDC, 0x96, 0x32, 0xFF };
    u8 green[4] = { 0x3C, 0xC8, 0x3C, 0xFF };
    s32 width = 11;
    s32 height = 77;
    s32 borderX = 2;
    s32 borderY = 2;

    if (D_800BD2D0->unk_A4 == 0x15D) {
        DrawScreenRect(x + 2, y + 2, x + 9, y + 75, 3, orange);
    }
    if ((D_800BD2D0->unk_A4 == 0x15E || D_800BD2D0->unk_A4 == 0x15F) && D_800BD2D0->unk_50 == 1) {
        DrawScreenRect(x + 2, y - (s32)(fraction * height) + 79, x + 9, y + 75, 3, green);
    } else {
        DrawScreenRect(x + borderX, y + height - (s32)(height * fraction) + borderY, x + width - borderX,
                       y + height - borderY, 3, blue);
    }
    DrawImagePlain(rsc_get_data(gIconTable[2]), x, y, 1, 0, 0, 0);
}

INCLUDE_RODATA("src/game/tu_0A450", D_800005D4);

INCLUDE_RODATA("src/game/tu_0A450", D_800005D8);

/* Draws two vertical bars in the frame gIconTable[2]: `back` in red behind `front` in green. */
/* NON_MATCHING: $s4/$s5 swapped */
#ifdef NON_MATCHING
void func_8000A8E8(s32 x, s32 y, f32 front, f32 back) {
    u8 red[4] = { 0xA1, 0x0F, 0x00, 0xFF };
    u8 green[4] = { 0x00, 0xBF, 0x0F, 0xC0 };
    s32 base = y + 77;
    s32 bottom = y + 75;
    s32 right = x + 9;
    s32 left = x + 2;

    DrawScreenRect(left, base - (s32)(back * 77.0f) + 2, right, bottom, 4, red);
    DrawScreenRect(left, base - (s32)(front * 77.0f) + 2, right, bottom, 3, green);
    DrawImagePlain(rsc_get_data(gIconTable[2]), x, y, 1, 0, 0, 0);
}
#else
INCLUDE_ASM("src/game/tu_0A450", func_8000A8E8);
#endif

/* Draws the count of an elemental item (gItems row) over its icon, with a black shadow. */
#define DRAW_ELEMENT(row, slot, x, y)                                                                     \
    if (gItems[row][0] > 0) {                                                                     \
        DrawImageCI8Plain(rsc_get_data(gIconTable[slot]),                                   \
                          rsc_get_data(gIconTable[(slot) + 1]), 238, 16, 1, 0, 0, 64, 64);    \
        if (gItems[row][0] >= 2) {                                                                \
            sprintf(buf, "%d", gItems[row][0]);                                                   \
            func_8001F28C(0, 0, 0, 255);                                                          \
            Text_SetPos((x) + 1, (y) + 1);                                                        \
            Text_PutsCentered(buf);                                                               \
            Text_SetPos((x) - 1, (y) - 1);                                                        \
            Text_PutsCentered(buf);                                                               \
            func_8001F28C(255, 255, 255, 255);                                                    \
            Text_SetPos(x, y);                                                                    \
            Text_PutsCentered(buf);                                                               \
        }                                                                                         \
    }

/* HUD (update function of the object made by Hud_Create): player health bar, enemy health
 * bar, current item, elemental items, charge or aim gauges, dinar count, on-screen message and
 * the timer of trigger D_80151818. In the hub areas only the health bar; once D_800BDE10 is set
 * it fades to black and shows the picture in SLOT_GAME_OVER. */
void Hud_Update(Object *obj) {
    char buf[64];
    u8 black[4];
    u8 aimColor[4] = { 0xC8, 0x28, 0x28, 0xB4 };
    s32 y;

    obj->priority = 13;
    if (D_800BCC58 == 0x2C || D_800BCC58 == 0x30 || D_800BCC58 == 0x3C || D_800BCC58 == 0x3D ||
        D_800BCC58 == 0x3E || D_800BCC58 == 0x3F || D_800BCC58 == 0x31) {
        Hud_DrawHealthBar(18, 12, (f32)D_800BD2D0->unk_B4 / (f32)D_800BD2D0->unk_B8, 0, 0);
        func_8001F28C(255, 255, 255, 255);
        Text_SetFont(0);
        func_8001F28C(0, 0, 0, 0);
        return;
    }
    if (D_800BDE10 != 0) {
        black[0] = black[1] = black[2] = 0;
        black[3] = obj->unk_18;
        DrawScreenGourQuad(0, 0, 320, 240, black, black, black, black, 1);
        obj->unk_18 += 10;
        if (obj->unk_18 >= 255) {
            obj->unk_18 = 255;
            DrawImageCI8Plain(rsc_get_data(gIconTable[SLOT_GAME_OVER]),
                              rsc_get_data(gIconTable[SLOT_GAME_OVER + 1]), 26, 108, 0, 0, 0, 320, 31);
        }
        return;
    }
    obj->unk_18 = 0;
    Hud_DrawHealthBar(18, 12, (f32)D_800BD2D0->unk_B4 / (f32)D_800BD2D0->unk_B8, 0, 255);
    if (D_800BD348->unk_64 != 0) {
        D_800BD348->unk_64--;
        if (D_800BD348->unk_5C <= 0) {
            D_800BD348->unk_64 = 0;
        }
        Hud_DrawHealthBar(18, 23, (f32)D_800BD348->unk_5C / (f32)D_800BD348->unk_60, 1, 255);
        y = 32;
    } else {
        D_800BD348->unk_58 = 0;
        y = 23;
    }
    if (gIconTable[SLOT_HUD_ITEM] == 0) {
        Item_LoadIcon(SLOT_HUD_ITEM, gDialogVars.unk_C8);
    }
    DrawImageCI8Scaled(rsc_get_data(gIconTable[SLOT_HUD_ITEM]), rsc_get_data(gIconTable[SLOT_HUD_ITEM + 1]),
                       22, y + 2, 0, 0, 0, 32, 32, 0.5f);
    if ((D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) && D_800BD2D0->unk_3C != 0) {
        if (D_800BD2D0->unk_20 <= 0) {
            D_801460D4 = 0;
        }
        DrawImageCI8Plain(rsc_get_data(gIconTable[3]), rsc_get_data(gIconTable[3 + 1]),
                          238, 16, 1, 0, 0, 64, 64);
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(60, 5, 269, 25);
        }
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(61, 7, 284, 42);
        }
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(62, 9, 269, 59);
        }
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(59, 11, 255, 42);
        }
    }
    if (D_800BD2D0->unk_10 == 5 && D_800BCCD0 == 0) {
        func_8000A8E8(275, 113, D_800BDA34, D_800BCCA8);
        if (gCamera->unk_28 == 4) {
            if (gAimTarget.obj != NULL) {
                if (D_800BDD30 == 0) {
                    aimColor[0] = 0xF0;
                    aimColor[1] = 0xF0;
                    aimColor[2] = 0x28;
                }
                DrawImageCI8Plain(rsc_get_data(D_800BD220), rsc_get_data(D_800BD228), 144, 104, 0, 0, 0, 32, 32);
            } else {
                DrawImageCI8Plain(rsc_get_data(D_800BD21C), rsc_get_data(D_800BD224), 144, 104, 0, 0, 0, 32, 32);
            }
        }
        if (D_801460F0 == 0 && D_800BDE08 - D_80146100 > 12) {
            DrawImagePlain(rsc_get_data(D_800BD214), 264, 77, 0, 0, 0, 0);
        } else {
            DrawImagePlain(rsc_get_data(D_800BD218), 264, 77, 0, 0, 0, 0);
        }
    } else if (D_800BD2D0->unk_4C.w != 0 && ((Object *)D_800BD2D0->unk_4C.w)->unk_3C == -99) {
        func_8000A724(275, 113, (f32)D_800C817C / 100000.0f);
    }
#if defined(VERSION_PAL)
    if (Dialog_CanStart(-2)) {
        D_pal_800BE008 = 1;
    }
#endif
    if (D_800BD2D0->unk_34 != -1 && D_800BCCD0 == 0
#if defined(VERSION_PAL)
        && D_pal_800BE008 != 0
#endif
    ) {
        if (D_800BD2D0->unk_48 == -1) {
            D_800BD2D0->unk_34 = 19;
        }
        DrawImageCI8Plain(rsc_get_data(gIconTable[D_800BD2D0->unk_34]), rsc_get_data(gIconTable[22]), 265, 194,
                          0, 0, 0, 32, 32);
    }
    DrawImagePlain(rsc_get_data(D_800BCCE8->unk_1C), 42, y + 2, 0, 0, 0, 0);
    Text_SetFont(1);
    sprintf(buf, "%d", gItems[1][0]);
    func_8001F28C(0, 0, 0, 255);
    Text_SetPos(69, y + 5);
    Text_PutsCentered(buf);
    func_8001F28C(255, 255, 255, 255);
    Text_SetPos(68, y + 4);
    Text_PutsCentered(buf);
    if (gMessageTimer != 0) {
        Text_SetFont(0);
        func_8001F28C(0, 0, 0, 255);
        Text_SetPos(161, 21);
        Text_PutsCentered(gMessageText);
        func_8001F28C(gMessageColor[0], gMessageColor[1], gMessageColor[2], 255);
        Text_SetPos(160, 20);
        Text_PutsCentered(gMessageText);
        gMessageTimer--;
    }
    func_8001F28C(255, 255, 255, 255);
    Text_SetFont(0);
    if (D_800BCC58 == 0 && gTriggers[D_80151818].done != 0 && gDialogVars.unk_8 == 1 && D_800BCCD0 == 0 &&
        gTriggers[D_8015186C].done == 0 && gTriggers[D_8015181C].done == 0) {
        if (D_80151F00 > 0) {
            Text_SetFont(0);
            func_8001F28C(0, 0, 0, 255);
            Text_SetPos(21, 151);
            Text_Puts("Time Left: ");
            Text_PutInt(D_80151F00);
            func_8001F28C(255, 255, 255, 255);
            Text_SetPos(20, 150);
            Text_Puts("Time Left: ");
            Text_PutInt(D_80151F00);
            D_80151F00--;
        } else {
            gTriggers[D_8015181C].unk_C = gDialogVars.unk_8;
        }
    }
}

/* Creates the HUD object (update Hud_Update). */
void Hud_Create(void) {
    Object *obj = Obj_Create(9, 0, 0, 0);

    obj->update = Hud_Update;
    obj->priority = 13;
    obj->unk_20 = 100;
}

/* Saves the position and unk_4..unk_C (restored by Obj_RestorePos). */
void Obj_SavePos(Object *obj) {
    obj->unk_160[0] = obj->unk_FC[0];
    obj->unk_160[1] = obj->unk_FC[1];
    obj->unk_160[2] = obj->unk_FC[2];
    obj->unk_F0 = obj->unk_4;
    obj->unk_F4 = obj->unk_8;
    obj->unk_F8 = obj->unk_C;
}

/* Restores the position and unk_4..unk_C saved by Obj_SavePos. */
void Obj_RestorePos(Object *obj) {
    obj->unk_FC[0] = obj->unk_160[0];
    obj->unk_FC[1] = obj->unk_160[1];
    obj->unk_FC[2] = obj->unk_160[2];
    obj->unk_4 = obj->unk_F0;
    obj->unk_8 = obj->unk_F4;
    obj->unk_C = obj->unk_F8;
}

/* Restores x, z and unk_4..unk_C saved by Obj_SavePos, keeping the height. */
void func_8000B730(Object *obj) {
    obj->unk_FC[0] = obj->unk_160[0];
    obj->unk_FC[2] = obj->unk_160[2];
    obj->unk_4 = obj->unk_F0;
    obj->unk_8 = obj->unk_F4;
    obj->unk_C = obj->unk_F8;
}

/* Restores the position saved by Obj_SavePos. */
void func_8000B75C(Object *obj) {
    obj->unk_FC[0] = obj->unk_160[0];
    obj->unk_FC[1] = obj->unk_160[1];
    obj->unk_FC[2] = obj->unk_160[2];
}

/* Does nothing (update of a used area exit). */
void func_8000B778(Object *obj) {
}

/* Update of an area exit (mojo kind 0x52, model slot 0x4D; unk_38: area): within 700 of the
 * player in every axis it stops updating; within 350 it enters the area. */
void AreaExit_Update(Object *obj) {
    f32 dx = obj->unk_FC[0] - D_800BD2D0->unk_FC[0];
    f32 dz = obj->unk_FC[2] - D_800BD2D0->unk_FC[2];
    f32 dy = obj->unk_FC[1] - D_800BD2D0->unk_FC[1];

    if (fabsf(dx) < 700.0 && fabsf(dy) < 700.0 && fabsf(dz) < 700.0) {
        obj->update = func_8000B778;
        obj->priority = 7;
    }
    if (fabsf(dx) < 350.0 && fabsf(dy) < 350.0 && fabsf(dz) < 350.0) {
        Area_SelectPlayerType(obj->unk_38, -1);
        Area_Enter(obj->unk_38, 1);
    } else {
        obj->update = Obj_NoOp;
    }
}

/* Per-frame function of the target marker (types 0x43/0x44): follows the object in unk_54 above
 * its head, spinning, with the model showing whether it can be locked on; drops the target
 * once it is dead, hidden or held, or the player is dead. */
void TargetMarker_Update(Object *obj) {
    Object *target = (Object *)obj->unk_54;
    s32 lockable;
    s32 height;

    if (target != NULL) {
        if (target->unk_B4 <= 0 || D_800BD2D0->unk_4C.w == (s32)target || target->update == Obj_NoOp ||
            target->unk_18 == 0) {
            if (obj->type != 0x43 && D_800BD2D0->unk_54 != 0) {
                func_8000C764(D_800BD2D0);
            }
            obj->unk_54 = 0;
        } else if (target->unk_A4 == 0x113) {
            obj->unk_54 = 0;
        }
    }
    if (D_800BD2D0->unk_B4 <= 0) {
        if (obj->type != 0x43 && D_800BD2D0->unk_54 != 0) {
            func_8000C764(D_800BD2D0);
        }
        obj->unk_54 = 0;
    }
    if (obj->unk_54 != 0) {
        obj->update = (void (*)(Object *))func_80012AB8;
        height = 400;
        switch (target->type) {
            case 0x2E:
                lockable = TRUE;
                height = 140;
                break;
            case 0x27:
            case 0x28:
            case 0x29:
            case 0x2A:
            case 0x2B:
            case 0x2C:
            case 0x2D:
            case 0x30:
            case 0x31:
            case 0x32:
            case 0x36:
                lockable = TRUE;
                height = 400;
                break;
            case 0x18:
                lockable = target->unk_170 == func_8004F9DC;
                break;
            case 0x16:
                height = 850;
                lockable = gDialogVars.unk_6C != 2;
                break;
            case 0x15:
                height = 500;
            default:
                lockable = FALSE;
                break;
        }
        if (lockable) {
            if (obj->type == 0x43) {
                obj->unk_17C = ModelSlot_GetDL(0x4F);
                obj->unk_10 = 0x4F;
            } else {
                obj->unk_17C = ModelSlot_GetDL(0x4E);
                obj->unk_10 = 0x4E;
            }
        } else if (obj->type == 0x43) {
            obj->unk_17C = ModelSlot_GetDL(0x51);
            obj->unk_10 = 0x51;
        } else {
            obj->unk_17C = ModelSlot_GetDL(0x50);
            obj->unk_10 = 0x50;
        }
        obj->unk_8 = (obj->unk_8 + 0x600) & 0xFFFF;
        obj->unk_FC[0] = target->unk_FC[0];
        obj->unk_FC[1] = target->unk_FC[1] + height;
        obj->unk_FC[2] = target->unk_FC[2];
    } else {
        obj->update = Obj_NoOp;
    }
}

/* Creates a static model object (type 0x42) of model slot `model` at scale 1. */
Object *func_8000BB28(s32 model) {
    Object *obj = func_80026748(model);

    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x42;
    obj->unk_44 = 1;
    obj->unk_18 = 255;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Destroy function of a trail effect: frees its two buffers. */
void func_8000BBC0(Object *obj) {
    free((void *)obj->unk_34);
    free((void *)obj->unk_40);
    Obj_Free(obj);
}

/* Creates a trail effect (drawn by DrawTrailEffect) between the points `start` and `end` of
 * the model matrix `mtxIndex`, `count` segments long (at most 16 points) in `color`. */
Object *TrailEffect_Create(s32 *mtxIndex, f32 *start, f32 *end, u8 *color, s32 count) {
    Object *obj = func_800267EC();
    f32 *points;
    s32 n;
    s32 r, g, b, a;

    obj->priority = 8;
    obj->unk_30 = (s32)mtxIndex;
    points = malloc(6 * sizeof(f32));
    points[0] = start[0];
    points[1] = start[1];
    points[2] = start[2];
    points[3] = end[0];
    points[4] = end[1];
    n = count * 2 + 2;
    points[5] = end[2];
    obj->unk_34 = (s32)points;
    if (n > 16) {
        n = 16;
    }
    obj->unk_40 = (u32)malloc(n * 12);
    obj->unk_44 = n;
    r = color[0];
    g = color[1];
    b = color[2];
    a = color[3];
    obj->unk_50 = -50;
    obj->update = (void (*)(Object *))DrawTrailEffect;
    obj->unk_4C.w = 0;
    obj->unk_3C = 0;
    obj->destroy = func_8000BBC0;
    obj->unk_48 = (r << 24) | (g << 16) | (b << 8) | a;
    obj->unk_38 = a;
    return obj;
}

/* Creates the target marker of the player (type 0x44, model slot 0x4E) gTargetMarker. */
Object *func_8000BD38(void) {
    Object *obj = func_80026748(0x4E);

    obj->unk_170 = TargetMarker_Update;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x44;
    obj->unk_54 = 0;
    obj->unk_18 = 255;
    gTargetMarker = obj;
    obj->scale[0] += 128.0f;
    obj->scale[1] += 128.0f;
    obj->scale[2] += 128.0f;
    return obj;
}

/* Creates the second target marker (type 0x43, model slot 0x4F) D_800BCA34. */
Object *func_8000BDE8(void) {
    Object *obj = func_80026748(0x4F);

    obj->unk_170 = TargetMarker_Update;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x43;
    obj->unk_54 = 0;
    obj->unk_18 = 255;
    D_800BCA34 = obj;
    obj->scale[0] += 128.0f;
    obj->scale[1] += 128.0f;
    obj->scale[2] += 128.0f;
    return obj;
}

/* Creates an object of type 6. */
void func_8000BE98(void) {
    Obj_Create(6, 0, 0, 0);
}

/* Creates the camera object gCamera. */
void Camera_Create(void) {
    Object *obj = Obj_Create(7, 0, 0, 0);

    obj->unk_170 = Camera_SetViewRotation;
    gCamera = obj;
}

/* Lands an object on the floor at `floorY`: stops its fall and, for a player that was falling
 * (unk_48 > 0), runs the landing of its player type. */
void func_8000BF04(Object *obj, f32 floorY) {
    obj->unk_FC[1] = floorY;
    obj->vel[1] = 0.0f;
    if (obj->unk_48 > 0) {
        if (obj->unk_10 > 0) {
            if (obj->unk_10 < 3) {
                Hercules_Actions(obj, 0);
            } else if (obj->unk_10 < 5) {
                Iolaus_Actions(obj, 0);
            }
        }
        if (obj->unk_48 > 0) {
            obj->unk_48 = 0;
        }
    }
}

/* Steps the gauge `value` (0..100000): mode 0 drains it by a growing amount (rate / 16 plus
 * D_800A868C, which grows every 32 frames); mode 0x8000 refills it by 10000 - rate when the
 * button A of controller `port` is pressed, else drains it every other frame. Returns the new
 * value (undefined for other modes). */
s32 func_8000BF78(s32 port, s32 mode, s32 value, s32 rate) {
    s32 result;
    s32 refill = 10000 - rate;

    rate >>= 4;
    if (mode != 0) {
        if (mode != 0x8000) {
            return result;
        }
        result = value;
        if (gContPressed[port] & A_BUTTON) {
            result += refill;
            D_800BDD44 = 0;
            D_800A868C = 0;
            if (result > 99999) {
                result = 100000;
            }
            return result;
        }
        if (D_800BDE08 & 1) {
            return result;
        }
        D_800A868C = rate + D_800A868C;
        result -= D_800A868C;
    } else {
        rate += D_800A868C;
        result = value - rate;
        if (!(D_800BDE08 & 0x1F)) {
            D_800A868C = rate;
        }
    }
    if (result < 0) {
        D_800A868C = 0;
        result = 0;
    }
    return result;
}

/* Empties the level bounding box (gLevelBoundsMin min, gLevelBoundsMax max). */
void func_8000C058(void) {
    gLevelBoundsMin[0] = 0x7FFFFFFF;
    gLevelBoundsMin[1] = 0x7FFFFFFF;
    gLevelBoundsMin[2] = 0x7FFFFFFF;
    gLevelBoundsMax[0] = -0x7FFFFFFF;
    gLevelBoundsMax[1] = -0x7FFFFFFF;
    gLevelBoundsMax[2] = -0x7FFFFFFF;
}

/* Grows the level bounding box by model slot `slot` placed at (x, y, z); D_800B5410 tracks
 * the lowest point. */
void func_8000C0A0(s32 slot, s32 x, s32 y, s32 z) {
    if (y + D_800F4BE8[slot][1] < D_800B5410) {
        D_800B5410 = y + D_800F4BE8[slot][1];
    }
    if (y + D_800F4BE8[slot][1] < D_800B5410) {
        D_800B5410 = y + D_800F4BE8[slot][1];
    }
    if (x + D_800F4BE8[slot][0] < gLevelBoundsMin[0]) {
        gLevelBoundsMin[0] = x + D_800F4BE8[slot][0];
    }
    if (x + D_800F2F10[slot][0] > gLevelBoundsMax[0]) {
        gLevelBoundsMax[0] = x + D_800F2F10[slot][0];
    }
    if (z + D_800F4BE8[slot][2] < gLevelBoundsMin[2]) {
        gLevelBoundsMin[2] = z + D_800F4BE8[slot][2];
    }
    if (gLevelBoundsMax[2] < z + D_800F2F10[slot][2]) {
        gLevelBoundsMax[2] = z + D_800F2F10[slot][2];
    }
}

/* Switches the player character in two steps. State 1 (when `newType` differs from the
 * player's): saves both characters' positions and headings, plays the swap animation on both
 * and points the camera at the player; returns state 2. State 2: turns the player into an NPC
 * at its saved place and the NPC `other` into the player of type `newType`, frees the old
 * player's resources (tag 5/7/9) and restores the camera. The state is kept in D_800BDDC8. */
/* NON_MATCHING: the ROM reloads the player type after clearing D_801460E8 */
#ifdef NON_MATCHING
void Player_Switch(Object *player, Object *other, s32 newType, s32 state) {
    Object *obj;
    s32 oldType;

    switch (state) {
        case 1:
            D_801460E8 = 0;
            if (player->unk_10 == newType) {
                state = 0;
                break;
            }
            oldType = player->unk_10;
            gTriggers[other->unk_6C].done = state;
            D_800BC980[0] = player->unk_FC[0];
            D_800BC980[1] = player->unk_FC[1];
            D_800BC980[2] = player->unk_FC[2];
            D_800BC990[0] = other->unk_FC[0];
            D_800BC990[1] = other->unk_FC[1];
            D_800BC990[2] = other->unk_FC[2];
            D_800BC970 = player;
            D_800BC974 = other;
            D_800BC9A0 = newType;
            D_800BC99C = oldType;
            D_800BC9A4 = player->unk_8;
            D_800BC9A8 = other->unk_8;
            switch (oldType) {
                case 1:
                case 2:
                    ModelActor_SetAnim(D_800BC970, 0x156, 0x100);
                    D_800BD450[0] = D_800BC970->unk_B4;
                    break;
                case 3:
                case 4:
                    ModelActor_SetAnim(D_800BC970, 0x73, 0x100);
                    D_800BD450[1] = D_800BC970->unk_B4;
                    break;
                case 5:
                    ModelActor_SetAnim(D_800BC970, 0x62, 0x100);
                    D_800BD450[2] = D_800BC970->unk_B4;
                    break;
            }
            switch (D_800BC9A0) {
                case 1:
                case 2:
                    ModelActor_SetAnim(D_800BC974, 0x156, 0x100);
                    break;
                case 3:
                case 4:
                    ModelActor_SetAnim(D_800BC974, 0x73, 0x100);
                    break;
                case 5:
                    ModelActor_SetAnim(D_800BC974, 0x62, 0x100);
                    break;
            }
            gCamera->unk_2C = (s32)D_800BC970;
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, 2, 1);
            state = 2;
            break;
        case 2:
            switch (D_800BC99C) {
                case 1:
                case 2:
                    obj = Hercules_InitNpc(D_800BC970, D_800BC980[0], D_800BC980[1], D_800BC980[2]);
                    obj->unk_8 = D_800BC9A4;
                    Resource_FreeTag(5);
                    DelayLoop();
                    break;
                case 3:
                case 4:
                    obj = Iolaus_InitNpc(D_800BC970, D_800BC980[0], D_800BC980[1], D_800BC980[2]);
                    obj->unk_8 = D_800BC9A4;
                    Resource_FreeTag(7);
                    DelayLoop();
                    break;
                case 5:
                    obj = Serena_InitNpc(D_800BC970, D_800BC980[0], D_800BC980[1], D_800BC980[2]);
                    obj->unk_8 = D_800BC9A4;
                    Resource_FreeTag(9);
                    DelayLoop();
                    break;
                default:
                    fatal_error("Unknown player idx free:%d\n", D_800BC99C);
                    break;
            }
            switch (D_800BC9A0) {
                case 1:
                case 2:
                    Hercules_LoadPlayer(D_800BC9A0);
                    DelayLoop();
                    DelayLoop();
                    obj = Hercules_Init(D_800BC974);
                    obj->unk_FC[0] = D_800BC990[0];
                    obj->unk_138 = D_800BC990[1];
                    obj->unk_FC[1] = D_800BC990[1];
                    obj->unk_8 = D_800BC9A8;
                    obj->unk_FC[2] = D_800BC990[2];
                    D_800BD2D0 = obj;
                    obj->unk_B4 = D_800BD450[0];
                    break;
                case 3:
                case 4:
                    Iolaus_LoadPlayer(D_800BC9A0);
                    DelayLoop();
                    DelayLoop();
                    obj = Iolaus_Init(D_800BC974);
                    obj->unk_FC[0] = D_800BC990[0];
                    obj->unk_138 = D_800BC990[1];
                    obj->unk_FC[1] = D_800BC990[1];
                    obj->unk_8 = D_800BC9A8;
                    obj->unk_FC[2] = D_800BC990[2];
                    D_800BD2D0 = obj;
                    obj->unk_B4 = D_800BD450[1];
                    break;
                case 5:
                    Serena_LoadPlayer();
                    DelayLoop();
                    DelayLoop();
                    obj = Serena_Init(D_800BC974);
                    obj->unk_FC[0] = D_800BC990[0];
                    obj->unk_138 = D_800BC990[1];
                    obj->unk_FC[1] = D_800BC990[1];
                    obj->unk_8 = D_800BC9A8;
                    obj->unk_FC[2] = D_800BC990[2];
                    D_800BD2D0 = obj;
                    obj->unk_B4 = D_800BD450[2];
                    break;
                default:
                    fatal_error("Unknown player idx set:%d\n", D_800BC9A0);
                    break;
            }
            D_800BCCB8 = D_800BC9A0;
            gDialogVars.unk_68 = D_800BC9A0;
            gCamera->unk_2C = (s32)D_800BD2D0;
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, 2, 0);
            D_800B5050.x = D_800BD2D0->unk_FC[0];
            D_800B5050.y = D_800BD2D0->unk_FC[1];
            D_800B53F8 = 1;
            D_800B5050.z = D_800BD2D0->unk_FC[2];
            D_800BCA34->unk_54 = 0;
            Player_GiveControl(D_800BD2D0);
            state = 0;
            D_800BD2D0->vel[1] = 0.0f;
            break;
    }
    D_800BDDC8 = state;
    D_800BD36C = D_800BD2D0;
}
#else
INCLUDE_ASM("src/game/tu_0A450", Player_Switch);
#endif

/* Drops the player's lock-on: plays the type's lock animation while alive and clears the
 * target (unk_54) and the marker gTargetMarker's target. */
void func_8000C764(Object *obj) {
    if (obj->unk_B4 > 0) {
        switch (obj->unk_10) {
            case 1:
            case 2:
                ModelActor_SetAnim(obj, 0x156, 0x100);
                break;
            case 3:
            case 4:
                ModelActor_SetAnim(obj, 0x73, 0x100);
                break;
            case 5:
                ModelActor_SetAnim(obj, 0x62, 0x100);
                break;
        }
        obj->unk_40 = 0;
    }
    obj->unk_54 = 0;
    gTargetMarker->unk_54 = 0;
}

/* Chooses the player's attack (unk_2C) against `target`: 2 when the target can be finished
 * (unk_54 >= unk_B0) and is in reach; while locked on (unk_54) and moving (unk_44 > 20), 4 (5
 * within 10 frames of a back attack) toward the target or 3 away from it; else 1 when moving,
 * 0 standing. Also keeps a 10-frame timer per stick quadrant (D_800A8694) while moving. */
/* NON_MATCHING: `target` is copied to $s1 at entry, in the ROM only before its first use */
#ifdef NON_MATCHING
void Player_ChooseAttack(Object *obj, Object *target) {
    s32 inReach = FALSE;
    s32 dir = 0;
    s32 i;
    s32 diff;
    s32 moving;

    if (obj->unk_50 == 0) {
        for (i = 0; i < 4; i++) {
            if (D_800A8694[i] > 0) {
                D_800A8694[i]--;
            }
        }
        if (obj->unk_44 > 20) {
            if (IN_RANGE(D_80146070, 0, 0x4000)) {
                D_800A8694[0] = 10;
            } else if (IN_RANGE(D_80146070, 0x4000, 0x8000)) {
                D_800A8694[1] = 10;
            } else if (IN_RANGE(D_80146070, 0x8000, 0xC000)) {
                D_800A8694[2] = 10;
            } else if (IN_RANGE(D_80146070, 0xC000, 0x10000)) {
                D_800A8694[3] = 10;
            }
        }
        if (D_800A8690 != 0) {
            D_800A8690--;
        }
        if (obj->unk_54 != 0) {
            diff = WrapAngleS16(D_80146070 + gCamera->unk_8 -
                                atan2s(target->unk_FC[0] - obj->unk_FC[0], target->unk_FC[2] - obj->unk_FC[2]));
            diff = ABS(diff);
            dir = 1;
            if (diff >= 0x3000) {
                dir = -(diff > 0x5000);
            }
            inReach = TRUE;
        } else if (target != NULL) {
            if (IN_RANGE(target->type, 0x1F, 0x24)) {
                inReach = Obj_InView(obj, target, 0x5000, 0);
            } else {
                inReach = TRUE;
                if (target->type == 0x1E) {
                    inReach = Obj_InView(obj, target, 0x5000, 0);
                }
            }
            dir = 1;
        }
        moving = obj->unk_44 > 20;
        if (target != NULL) {
            if (target->unk_B0 <= target->unk_54 && inReach) {
                obj->unk_2C = 2;
                return;
            }
            if (obj->unk_54 != 0) {
                if (dir == 1 && moving) {
                    if (D_800A8690 != 0) {
                        obj->unk_2C = 5;
                    } else {
                        obj->unk_2C = 4;
                    }
                    return;
                }
                if (dir == -1 && moving) {
                    obj->unk_2C = 3;
                    D_800A8690 = 10;
                    return;
                }
            }
        }
        if (moving) {
            obj->unk_2C = 1;
        } else {
            obj->unk_2C = 0;
        }
    } else {
        obj->unk_2C = 0;
    }
}
#else
INCLUDE_ASM("src/game/tu_0A450", Player_ChooseAttack);
#endif

/* Loads the HUD pictures into their gIconTable slots (allocation tag 3). */
void func_8000CAC8(void) {
    SetAllocTag(3);
    gIconTable[0] = Resource_Load(RES(0x496, 0x478));
    gIconTable[1] = Resource_Load(RES(0x497, 0x479));
    gIconTable[2] = Resource_Load(RES(0x806, 0x7E6));
    gIconTable[15] = Resource_Load(RES(0x171, 0x173));
    gIconTable[16] = Resource_Load(RES(0x175, 0x177));
    gIconTable[17] = Resource_Load(RES(0x16F, 0x171));
    gIconTable[18] = Resource_Load(RES(0x172, 0x174));
    gIconTable[19] = Resource_Load(RES(0x170, 0x172));
    gIconTable[20] = Resource_Load(RES(0x176, 0x178));
    gIconTable[21] = Resource_Load(RES(0x173, 0x175));
    gIconTable[22] = Resource_Load(RES(0x174, 0x176));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[22]), 0);
    gIconTable[23] = Resource_Load(RES(0x22E, 0x22F));
    gIconTable[24] = Resource_Load(RES(0x22F, 0x230));
    gIconTable[25] = Resource_Load(RES(0x230, 0x231));
    gIconTable[26] = Resource_Load(RES(0x231, 0x232));
    SetAllocTag(1);
}

/* Loads the shared item models and creates one hidden model actor (type 0xB, 1/16 scale) for
 * each, in gItemModelActors[0]..gItemModelActors[10]. */
void func_8000CBF8(void) {
    Object *obj;

    func_8003F874(0);
    Resource_LoadModel(0x40, RES(0x7FA, 0x7DA));
    Resource_LoadModel(0x41, RES(0x7FD, 0x7DD));
    Resource_LoadModel(0x42, RES(0x7FB, 0x7DB));
    Resource_LoadModel(0x43, RES(0x7FF, 0x7DF));
    Resource_LoadModel(0x44, RES(0x7FC, 0x7DC));
    Resource_LoadModel(0x45, RES(0x801, 0x7E1));
    Resource_LoadModel(0x46, RES(0x851, 0x831));
    Resource_LoadModel(0x47, RES(0x852, 0x832));
    Resource_LoadModel(0x48, RES(0x853, 0x833));
    Resource_LoadModel(0x49, RES(0x60D, 0x5EE));
    Resource_LoadModel(0x4A, RES(0x1AA, 0x1AC));
    func_8003F874(1);
    Resource_LoadSka(3, RES(0x7FE, 0x7DE), 0);
    Resource_LoadSka(4, RES(0x800, 0x7E0), 0);
    Resource_LoadSka(5, RES(0x802, 0x7E2), 0);
    Resource_LoadSka(6, RES(0x1AB, 0x1AD), 0);
    obj = ModelActor_Create(0x40, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    gItemModelActors[0] = obj;
    obj = ModelActor_Create(0x42, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[1] = obj;
    obj = ModelActor_Create(0x44, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[2] = obj;
    obj = ModelActor_Create(0x46, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[3] = obj;
    obj = ModelActor_Create(0x47, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[4] = obj;
    obj = ModelActor_Create(0x48, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[5] = obj;
    obj = ModelActor_Create(0x49, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[6] = obj;
    obj = ModelActor_Create(0x4A, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[7] = obj;
    obj = ModelActor_Create(0x41, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[8] = obj;
    obj = ModelActor_Create(0x43, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[9] = obj;
    obj = ModelActor_Create(0x45, 0, 0, 0);
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_170 = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->type = 0xB;
    obj->unk_C0 = 0;
    gItemModelActors[10] = obj;
}

/* Per-frame function set by mojo kind 0x56 (a falling block): once the player is within unk_54 (or at
 * once when unk_54 <= 0) it shakes the screen and starts the rumble sound; after unk_3C
 * frames it moves by unk_34 per frame for unk_30 frames while shaking; then it stops the
 * sound and, with unk_40 > 0, becomes a breakable object (type 0x40) of that health. */
void func_8000D170(Object *obj) {
    if (obj->unk_170 == Obj_NoOp) {
        obj->unk_170 = func_8000D170;
    }
    if (obj->unk_8C != 0) {
        if (obj->unk_8C >= 3) {
            obj->unk_8C--;
        } else if (obj->unk_30 > 0) {
            obj->unk_30--;
            obj->unk_FC[1] += obj->unk_34;
            ScreenShake(obj->unk_2C);
        } else {
            obj->unk_170 = Obj_NoOp;
            ((Object *)obj->unk_190)->destroy((Object *)obj->unk_190);
            if ((s32)obj->unk_40 > 0) {
                obj->type = 0x40;
                obj->unk_30 = 0;
                obj->unk_B4 = obj->unk_B8 = obj->unk_40;
            }
        }
    } else if (obj->unk_54 <= 0 || obj->unk_54 >= Obj_Distance(D_800BD2D0, obj, 0, 1)) {
        ScreenShake(obj->unk_2C);
        obj->unk_8C = obj->unk_3C + 1;
        obj->unk_190 = (s32)SoundEmitter_Create(0x15, 0, 0);
    }
}

/* Creates a model actor (type 0x48) of model slot `model` at (x, y, z). Model 0x38 also gets
 * its breaking piece (model slot 0x39) and breaks when the player comes near (func_8000D45C). */
Object *func_8000D298(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *piece;
    f32 fx, fy, fz;

    obj->priority = 2;
    fx = x;
    fy = y;
    fz = z;
    obj->unk_18 = 255;
    obj->unk_FC[0] = fx;
    obj->unk_FC[1] = fy;
    obj->unk_FC[2] = fz;
    obj->unk_138 = fy;
    obj->unk_8C = 0;
    obj->unk_28 = 0;
    obj->unk_170 = Obj_NoOp;
    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 1, 0, 1, 0);
    obj->type = 0x48;
    obj->scale[0] = 1.0f;
    obj->scale[1] = 1.0f;
    obj->scale[2] = 1.0f;
    if (model == 0x38) {
        ModelActor_SetAnim(obj, 2, 0x100);
        obj->unk_170 = func_8000D45C;
        func_8001B068(0x39, RES(0x4E1, 0x4C3), 0, 0, 0, 1);
        piece = func_80026748(0x39);
        piece->update = Obj_NoOp;
        piece->unk_170 = Obj_NoOp;
        piece->unk_58 = D_800BDB30;
        piece->unk_14 = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
        piece->type = 3;
        piece->unk_C0 = 0;
        piece->unk_FC[0] = fx;
        piece->unk_FC[1] = fy;
        piece->unk_FC[2] = fz;
        obj->unk_88 = (s32)piece;
    }
    return obj;
}

/* Per-frame function of model 0x38 (func_8000D298): when the player comes within unk_54 it
 * plays its animation once with sound 0x39; at the end it is replaced by its piece (unk_88),
 * which fades out (func_8000D5E0). */
/* NON_MATCHING: the ROM stores the piece's unk_C0 from a copy of the return value, not 1 */
#ifdef NON_MATCHING
void func_8000D45C(Object *obj) {
    Object *piece;
    s32 done;

    if (obj->unk_8C == 1) {
        done = ModelActor_AnimOnce(obj);
        if (done == 1) {
            piece = (Object *)obj->unk_88;
            piece->update = (void (*)(Object *))func_80014044;
            piece->unk_C0 = done;
            piece->unk_4 = obj->unk_4;
            piece->unk_8 = obj->unk_8;
            piece->unk_18 = 255;
            piece->unk_C = obj->unk_C;
            func_8000D5E0(piece, 10, 6);
            obj->update = Obj_NoOp;
            obj->destroy(obj);
        }
    } else if (obj->unk_54 >= Obj_Distance(D_800BD2D0, obj, 0, 1)) {
        Audio_PlaySfxAt(0x39, 0, 5000.0f, obj->unk_FC, 0);
        obj->unk_8C = 1;
        ModelActor_AnimOnce(obj);
    }
}
#else
INCLUDE_ASM("src/game/tu_0A450", func_8000D45C);
#endif

/* Fade-out (set by func_8000D5E0): waits unk_8C frames, then lowers the alpha unk_18 by unk_88
 * per frame and destroys the object at 0. */
void func_8000D550(Object *obj) {
    if (obj->unk_8C == 1) {
        obj->unk_18 -= obj->unk_88;
        if (obj->unk_18 <= 0) {
            obj->unk_18 = 0;
            obj->destroy(obj);
        }
    } else {
        obj->unk_8C--;
        if (obj->unk_8C <= 0) {
            obj->unk_C0 = 0;
            obj->priority = 7;
            obj->unk_18 -= obj->unk_88;
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                obj->destroy(obj);
                return;
            }
            obj->unk_8C = 1;
        }
    }
}

/* Makes an object fade out by `step` per frame after `delay` frames (func_8000D550). */
void func_8000D5E0(Object *obj, s32 delay, s32 step) {
    obj->unk_88 = step;
    obj->unk_8C = delay;
    obj->unk_170 = func_8000D550;
}

/* Per-frame function of the item shown on pickup (func_8000DB80): stays 250 units in front of
 * the camera, spinning; after unk_8C frames (at once while D_800BCCD0 is clear) it fades out
 * and, for model slot 0x69, destroys itself. */
void func_8000D5F8(Object *obj) {
    s32 pitch = (gCamera->unk_4 + 0x260) & 0xFFFF;
    s32 yaw = (gCamera->unk_8 - 0x930) & 0xFFFF;

    obj->unk_FC[0] = gCamera->unk_FC[0] + func_8001C724(func_8001C6E4(250, pitch), yaw);
    obj->unk_FC[1] = gCamera->unk_FC[1] + func_8001C724(250, pitch);
    obj->unk_FC[2] = gCamera->unk_FC[2] + func_8001C6E4(func_8001C6E4(250, pitch), yaw);
    if (D_800BCCD0 == 0) {
        obj->unk_8C = 0;
    }
    if (obj->unk_8C == 0 || --obj->unk_8C == 0) {
        if (obj->unk_18 < 6) {
            obj->update = Obj_NoOp;
            obj->unk_18--;
        } else {
            obj->unk_18 -= 10;
        }
        if (obj->unk_18 <= 0) {
            obj->unk_170 = Obj_NoOp;
            obj->unk_18 = 0;
            if (obj->unk_10 == 0x69) {
                obj->destroy(obj);
            }
            return;
        }
    }
    obj->unk_8 = (obj->unk_8 + 0x300) & 0xFFFF;
    obj->unk_4 = gCamera->unk_4;
    obj->unk_C = gCamera->unk_C;
}

/* Shows the model of `item` in front of the camera when it is picked up (func_8000DB80); the
 * item model is loaded into slot 0x69, some items use a fixed model slot. */
void Item_ShowPickup(s32 item) {
    u32 renderState = 0;
    s32 slot = 0x69;
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(4);
    switch (item) {
        case 0x3:
            func_8001B018(0x69, RES(0x521, 0x503), 0, 0);
            break;
        case 0x4:
            func_8001B018(0x69, RES(0x524, 0x506), 0, 0);
            break;
        case 0x5:
            func_8001B018(0x69, RES(0x572, 0x553), 0, 0);
            break;
        case 0x6:
            func_8001B018(0x69, RES(0x592, 0x573), 0, 0);
            break;
        case 0x7:
            func_8001B018(0x69, RES(0x5A1, 0x582), 0, 0);
            break;
        case 0xC:
            func_8001B018(0x69, RES(0x55F, 0x540), 0, 0);
            break;
        case 0xD:
            func_8001B018(0x69, RES(0x560, 0x541), 0, 0);
            break;
        case 0xE:
            func_8001B018(0x69, RES(0x561, 0x542), 0, 0);
            break;
        case 0xF:
            func_8001B018(0x69, RES(0x562, 0x543), 0, 0);
            break;
        case 0x10:
            func_8001B018(0x69, RES(0x563, 0x544), 0, 0);
            break;
        case 0x11:
            func_8001B018(0x69, RES(0x564, 0x545), 0, 0);
            break;
        case 0x12:
            func_8001B018(0x69, RES(0x549, 0x52A), 0, 0);
            break;
        case 0x13:
        case 0x14:
            func_8001B018(0x69, RES(0x554, 0x535), 0, 0);
            break;
        case 0x38:
            func_8001B018(0x69, RES(0x58D, 0x56E), 0, 0);
            break;
        case 0x15:
        case 0x16:
        case 0x17:
        case 0x18:
        case 0x19:
        case 0x1A:
        case 0x1B:
        case 0x1F:
        case 0x39:
        case 0x41:
        case 0x42:
        case 0x43:
        case 0x45:
            func_8001B018(0x69, RES(0x557, 0x538), 0, 0);
            break;
        case 0x1C:
            func_8001B018(0x69, RES(0x525, 0x507), 0, 0);
            break;
        case 0x1D:
            func_8001B018(0x69, RES(0x51E, 0x500), 0, 0);
            break;
        case 0x1E:
        case 0x44:
            func_8001B018(0x69, RES(0x54C, 0x52D), 0, 0);
            break;
        case 0x20:
            func_8001B018(0x69, RES(0x59E, 0x57F), 0, 0);
            break;
        case 0x21:
            func_8001B018(0x69, RES(0x591, 0x572), 0, 0);
            break;
        case 0x22:
            func_8001B018(0x69, RES(0x528, 0x50A), 0, 0);
            break;
        case 0x23:
            func_8001B018(0x69, RES(0x55A, 0x53B), 0, 0);
            break;
        case 0x24:
            func_8001B018(0x69, RES(0x579, 0x55A), 0, 0);
            break;
        case 0x25:
            func_8001B018(0x69, RES(0x57A, 0x55B), 0, 0);
            break;
        case 0x26:
            func_8001B018(0x69, RES(0x57B, 0x55C), 0, 0);
            break;
        case 0x27:
            func_8001B018(0x69, RES(0x57C, 0x55D), 0, 0);
            break;
        case 0x28:
            func_8001B018(0x69, RES(0x57D, 0x55E), 0, 0);
            break;
        case 0x29:
            func_8001B018(0x69, RES(0x57E, 0x55F), 0, 0);
            break;
        case 0x32:
            func_8001B018(0x69, RES(0x598, 0x579), 0, 0);
            break;
        case 0x31:
            func_8001B018(0x69, RES(0x59B, 0x57C), 0, 0);
            break;
        case 0x34:
            func_8001B018(0x69, RES(0x5A4, 0x585), 0, 0);
            break;
        case 0x33:
            func_8001B018(0x69, RES(0x5A7, 0x588), 0, 0);
            break;
        case 0x2E:
            func_8001B018(0x69, RES(0x590, 0x571), 0, 0);
            break;
        case 0x2F:
            func_8001B018(0x69, RES(0x590, 0x571), 0, 0);
            break;
        case 0x30:
            func_8001B018(0x69, RES(0x575, 0x556), 0, 0);
            break;
        case 0x3B:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x59;
            break;
        case 0x3C:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x5A;
            break;
        case 0x3D:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x5B;
            break;
        case 0x3E:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x5C;
            break;
        case 0x2A:
            func_8001B018(0x69, RES(0x51B, 0x4FD), 0, 0);
            break;
        case 0x2B:
            renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
            func_8001B018(0x69, RES(0x567, 0x548), 0, 0);
            break;
        case 0x2C:
            func_8001B018(0x69, RES(0x56F, 0x550), 0, 0);
            break;
        case 0x2D:
            func_8001B018(0x69, RES(0x56C, 0x54D), 0, 0);
            break;
        case 0x47:
            func_8001B018(0x69, RES(0x53E, 0x51F), 0, 0);
            break;
        case 0x48:
            func_8001B018(0x69, RES(0x535, 0x516), 0, 0);
            break;
        case 0x49:
            func_8001B018(0x69, RES(0x538, 0x519), 0, 0);
            break;
        case 0x4A:
            func_8001B018(0x69, RES(0x53B, 0x51C), 0, 0);
            break;
        default:
            SetAllocTag(tag);
            return;
    }
    obj = func_8000DB80(slot);
    if (renderState != 0) {
        obj->unk_14 = renderState;
    }
    if (D_800BC9B0 != NULL) {
        D_800BC9B0->unk_8C = 0;
    }
    D_800BC9B0 = obj;
    SetAllocTag(tag);
}

/* Destroy function of the item shown on pickup: frees it and the model resources (tag 4). */
void func_8000DB3C(Object *obj) {
    if (obj == D_800BC9B0) {
        D_800BC9B0 = NULL;
    }
    Obj_Free(obj);
    Resource_FreeTag(4);
    DelayLoop();
}

/* Creates the item shown on pickup (type 8) from model slot `slot`, in front of the camera. */
Object *func_8000DB80(s32 slot) {
    Object *obj = func_80026748(slot);
    s32 pitch;
    s32 yaw;

    obj->destroy = func_8000DB3C;
    obj->priority = 8;
    obj->unk_170 = func_8000D5F8;
    obj->update = (void (*)(Object *))func_80012AB8;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_18 = 255;
    obj->type = 8;
    obj->unk_8C = 240;
    obj->unk_8 = gCamera->unk_8;
    obj->unk_4 = gCamera->unk_4;
    obj->unk_C = gCamera->unk_C;
    pitch = (gCamera->unk_4 + 0x260) & 0xFFFF;
    yaw = (gCamera->unk_8 - 0x930) & 0xFFFF;
    obj->unk_FC[0] = gCamera->unk_FC[0] + func_8001C724(func_8001C6E4(250, pitch), yaw);
    obj->unk_FC[1] = gCamera->unk_FC[1] + func_8001C724(250, pitch);
    obj->unk_FC[2] = gCamera->unk_FC[2] + func_8001C6E4(func_8001C6E4(250, pitch), yaw);
    return obj;
}

/* Areas 0x18..0x2B and 0x37..0x3B: entering or leaving one fades through black and saves or
 * restores the camera. */
#define AREA_IS_INSIDE(area) (IN_RANGE(area, 0x18, 0x2C) || IN_RANGE(area, 0x37, 0x3C))
#define AREA_CROSSES_INSIDE(a, b)                                       \
    (IN_RANGE(a, 0x18, 0x2C) || IN_RANGE(b, 0x18, 0x2C) ||              \
     IN_RANGE(a, 0x37, 0x3C) || IN_RANGE(b, 0x37, 0x3C))

/* Per-frame function of a warp (mojo kind 0x53, "WARP"/"CUBE"; unk_2C: area it leads to,
 * unk_30: warp-in point id, unk_34 == 1: the player fades out first). State unk_7C: 0 waits for
 * the player within unk_54; 1 starts the fade; 2 waits for it (fade state D_800A86A8); 3 changes
 * the area if needed, puts the player at the warp-in point D_800A86A4 with its path and camera. */
void Warp_Update(Object *obj) {
    Object *point = NULL;
    s32 wasInside = FALSE;
    s32 i;
    Object *cam;

    switch (obj->unk_7C) {
        case 0:
            if (D_800BD2D0->unk_48 == 0 && obj->unk_54 >= Obj_Distance(D_800BD2D0, obj, 1, 1)) {
                D_800A86A4 = obj->unk_30;
                Player_TakeControl(D_800BD2D0);
                if (D_800BCC58 == obj->unk_2C) {
                    Audio_PlaySfxAt(0x63, 0, 5000.0f, D_800BD2D0->unk_FC, 0);
                }
                D_800C8174 = 1;
                obj->unk_7C = 1;
            }
            break;
        case 1:
            if (obj->unk_34 == 1) {
                if (D_800BD2D0->unk_18 >= 0) {
                    D_800BD2D0->priority = 8;
                    D_800BD2D0->unk_18 -= 16;
                    if (D_800BD2D0->unk_18 <= 0) {
                        D_800BD2D0->unk_18 = 0;
                        if (D_800BCC58 != obj->unk_2C) {
                            if (AREA_CROSSES_INSIDE(obj->unk_2C, D_800BCC58)) {
                                D_800A86A8 = 7;
                                Fade_Start(1, 2);
                                obj->unk_7C = 2;
                            } else {
                                D_800A86A8 = 2;
                                Fade_Start(1, 0);
                                obj->unk_7C = 2;
                            }
                        } else {
                            obj->unk_7C = 3;
                        }
                    }
                }
            } else {
                if (D_800BCC58 != obj->unk_2C) {
                    if (AREA_CROSSES_INSIDE(obj->unk_2C, D_800BCC58)) {
                        D_800A86A8 = 7;
                        Fade_Start(1, 2);
                        obj->unk_7C = 2;
                    } else {
                        D_800A86A8 = 2;
                        Fade_Start(1, 0);
                        obj->unk_7C = 2;
                    }
                } else {
                    obj->unk_7C = 3;
                }
            }
            break;
        case 2:
            if (gFadeState == D_800A86A8) {
                obj->unk_7C = 3;
                if (AREA_IS_INSIDE(obj->unk_2C)) {
                    gCamera->type = 7;
                    Camera_Save();
                }
            }
            break;
        case 3:
            if (AREA_IS_INSIDE(D_800BCC58)) {
                wasInside = TRUE;
            }
            if (D_800BCC58 != obj->unk_2C) {
                Area_SelectPlayerType(obj->unk_2C, D_800BD2D0->unk_10);
                if (D_800A86A8 == 7) {
                    Area_Enter(obj->unk_2C, 0);
                    Fade_Start(0, 2);
                } else {
                    Area_Enter(obj->unk_2C, 0);
                    Fade_Start(0, 0);
                }
            }
            D_800BD2D0->unk_18 = 255;
            D_800BD2D0->priority = 2;
            for (i = 0; i < gWarpInCount; i++) {
                point = gWarpInPoints[i];
                if (point->unk_30 == D_800A86A4) {
                    D_800BD2D0->unk_FC[0] = point->unk_FC[0];
                    D_800BD2D0->unk_FC[1] = point->unk_FC[1];
                    D_800BD2D0->unk_FC[2] = point->unk_FC[2];
                    D_800BD2D0->unk_138 = point->unk_FC[1];
                    D_800BD2D0->unk_8 = point->unk_8;
                    if (point->unk_38 > 0) {
                        switch (D_800BD2D0->unk_10) {
                            case 1:
                            case 2:
                                D_800BD2D0->unk_5C = 0;
                                D_800BD2D0->unk_60 = point->unk_38 - 1;
                                D_800BD2D0->unk_170 = Hercules_WalkPath;
                                break;
                            case 3:
                            case 4:
                                D_800BD2D0->unk_8C = 0;
                                D_800BD2D0->unk_5C = point->unk_38 - 1;
                                D_800BD2D0->unk_170 = Iolaus_WalkPath;
                                break;
                            case 5:
                                D_800BD2D0->unk_8C = 0;
                                D_800BD2D0->unk_5C = point->unk_38 - 1;
                                D_800BD2D0->unk_170 = Serena_WalkPath;
                                break;
                        }
                    }
                    break;
                }
            }
            if (point != NULL) {
                D_800BCCA4 = NULL;
                for (i = 0; i < gGenObjCameraCount; i++) {
                    cam = gGenObjCameras[i];
                    if (point->unk_30 == cam->unk_2C) {
                        switch (cam->unk_30) {
                            case 0:
                                Camera_SetMode(gCamera, 12, 0);
                                break;
                            case 1:
                                D_800BCCA4 = cam;
                                D_800BDD20 = D_800BD2D0;
                                gCamera->unk_2C = (s32)D_800BD2D0;
                                gCamera->unk_80 = (s32)cam;
                                gCamera->unk_34 = 0;
                                Camera_SetMode(gCamera, 10, 0);
                                break;
                        }
                        break;
                    }
                }
            }
            if (D_800BCCA4 == NULL) {
                if (wasInside || D_800BDDB0 != 0) {
                    D_800BDDB0 = 0;
                    Camera_Restore();
                    if (D_800BCC58 == 0x12) {
                        gCamera->unk_2C = (s32)D_800BD2D0;
                    }
                } else {
                    gCamera->unk_28 = -1;
                    Camera_SetMode(gCamera, 2, 1);
                }
            } else {
                D_800BDD50 = 0;
            }
            D_800C8174 = 0;
            obj->unk_7C = 0;
            Player_GiveControl(D_800BD2D0);
            break;
    }
}

/* Gives the player back its normal per-frame function (unless it walks a path), outside demos
 * and while alive. */
void Player_GiveControl(Object *obj) {
    if (D_800BDDD0 == 0 && D_800BD2D0->unk_B4 > 0) {
        switch (obj->unk_10) {
            case 1:
            case 2:
                if (obj->unk_170 != Hercules_WalkPath) {
                    obj->unk_170 = Hercules_Update;
                }
                break;
            case 3:
            case 4:
                if (obj->unk_170 != Iolaus_WalkPath) {
                    obj->unk_170 = Iolaus_Update;
                }
                break;
            case 5:
                if (obj->unk_170 != Serena_WalkPath) {
                    obj->unk_170 = Serena_Update;
                }
                break;
        }
    }
}

/* Takes control from the player: clears its unk_48 (kept at -1, and at -2 in area 0xC) and
 * sets the idle per-frame function of its type. */
void Player_TakeControl(Object *obj) {
    if (obj->unk_48 != -1 && (obj->unk_48 != -2 || D_800BCC58 != 0xC)) {
        obj->unk_48 = 0;
    }
    switch (obj->unk_10) {
        case 1:
        case 2:
            obj->unk_170 = func_80071684;
            break;
        case 3:
        case 4:
            obj->unk_170 = func_8006A520;
            break;
        case 5:
            obj->unk_170 = func_80075940;
            break;
        default:
            obj->unk_170 = Obj_NoOp;
            break;
    }
}

/* Update of an object playing a one-shot animation on the object unk_2C (copying its position
 * and rotation): at the end it fades out by 10 per frame, then destroys both. */
void func_8000E438(Object *obj) {
    Object *host = NULL;

    if ((Object *)obj->unk_2C != NULL) {
        host = (Object *)obj->unk_2C;
        obj->unk_FC[0] = host->unk_FC[0];
        obj->unk_FC[1] = host->unk_FC[1];
        obj->unk_FC[2] = host->unk_FC[2];
        obj->unk_8 = host->unk_8;
        obj->unk_C = host->unk_C;
        obj->unk_4 = host->unk_4;
    }
    obj->priority = 2;
    if (ModelActor_AnimOnce(obj) == 1) {
        obj->unk_C0 = 0;
        if (host != NULL) {
            obj->unk_C0 = 0;
        }
        obj->priority = 7;
        if (obj->unk_18 == 255) {
            Obj_DropItem(host);
        }
        obj->unk_18 -= 10;
        if (obj->unk_18 <= 0) {
            obj->unk_18 = 0;
            obj->update = Obj_NoOp;
            obj->unk_170 = Obj_NoOp;
            obj->unk_2C = 0;
            gThrownObject = 0;
            if (host != NULL) {
                host->destroy(host);
                func_8003FED4(obj);
            } else {
                obj->destroy(obj);
            }
        }
    }
}

/* Per-frame function of a chest (mojo kinds 0x4F/0x52, ")CHEST"): plays animation 7 or 8 once
 * when gDialogVars.unk_74 / unk_78 name this chest (unk_48). */
void Chest_Update(Object *obj) {
    if (obj->unk_A4 == 7 || obj->unk_A4 == 8) {
        ModelActor_AnimOnce(obj);
    }
    if (gDialogVars.unk_74 == obj->unk_48) {
        ModelActor_SetAnim(obj, 7, 0x100);
        gDialogVars.unk_74 = -1;
    } else if (gDialogVars.unk_78 == obj->unk_48) {
        ModelActor_SetAnim(obj, 8, 0x100);
        gDialogVars.unk_78 = -1;
    }
}

/* Builds the dialog names of an area: D_800C7FA8[i] "DLROOM_<room>_<i>" in the inside areas
 * (rooms numbered from area 0x18), else "DLV<first 4 letters of the area name>_<i>", and
 * gChestDialogNames[i] "DLCHEST_<area name>_<i>", for i 0..15. */
/* NON_MATCHING: the ROM keeps area * 20 and the name table in separate registers */
#ifdef NON_MATCHING
void Area_MakeDialogNames(s32 area) {
    char prefix[16];
    s32 i;
    s32 n;

    for (i = 0; i < 16; i++) {
        if ((area >= 0x18 && area < 0x2C) || (area >= 0x37 && area < 0x3C)) {
            sprintf(D_800C7FA8[i], "DLROOM_%d_%d", area - 0x17, i);
        } else {
            n = 4;
            if ((u32)strlen(gLevelTable[area].name) < 5) {
                n = strlen(gLevelTable[area].name);
            }
            strncpy(prefix, strupr(gLevelTable[area].name), n);
            sprintf(D_800C7FA8[i], "DLV%s_%d", prefix, i);
        }
    }
    for (i = 0; i < 16; i++) {
        sprintf(gChestDialogNames[i], "DLCHEST_%s_%d", strupr(gLevelTable[area].name), i);
    }
}
#else
INCLUDE_ASM("src/game/tu_0A450", Area_MakeDialogNames);
#endif

/* Crushes the player (sound 0x2A-0x2C at most every 8 frames, a hurt animation). */
#define CRUSH_PLAYER()                                                                         \
    if (D_800BD2D0->unk_DC == 0) {                                                             \
        Audio_PlaySfxAt(guRandom() % 3 + 0x2A, 1, 4000.0f, D_800BD2D0->unk_FC, 0);             \
        D_800BD2D0->unk_DC = 8;                                                                \
    }                                                                                          \
    if (guRandom() & 1) {                                                                      \
        ModelActor_SetAnim(D_800BD2D0, 0x14A, 0x100);                                          \
    } else {                                                                                   \
        ModelActor_SetAnim(D_800BD2D0, 0x14B, 0x100);                                          \
    }                                                                                          \
    D_800C818C = 50;                                                                           \
    D_800BD9DC = 1;                                                                            \
    D_800BD2D0->unk_40 = 7

/* Per-frame function of a moving trap (mojo kind 0x50: "LBBLADE", "LBSLAB", "LBSPIK") along
 * axis unk_2C, unk_34 units from its start (unk_74..unk_7C) at speed unk_40 out and unk_44 back,
 * waiting unk_3C / unk_38 ticks at the ends (state unk_84; first start after unk_50; unk_80 links
 * it to the player's unk_80). It carries the player standing on it, pushes the player out of its
 * box, and with unk_30 > 0 crushes the player on its leading side (unk_4C) for unk_30 damage.
 * unk_190 is its sound emitter. */
/* NON_MATCHING: the moved distance is made absolute before unk_70/unk_34 are loaded */
#ifdef NON_MATCHING
void MovingTrap_Update(Object *obj) {
    f32 *pos;
    f32 *vel;
    s32 start;
    s32 carries = FALSE;
    s32 crushes = FALSE;
    s32 snap = 0;
    s32 contact = obj->unk_48;
    s32 side = obj->unk_4C.w;
    s32 prev;
    s32 moved;
    s32 delay;
    f32 x, y, z;

    switch (obj->unk_2C) {
        case 0:
            vel = &obj->vel[0];
            start = obj->unk_74;
            pos = &obj->unk_FC[0];
            break;
        case 1:
            vel = &obj->vel[1];
            start = obj->unk_78;
            pos = &obj->unk_FC[1];
            break;
        case 2:
            vel = &obj->vel[2];
            pos = &obj->unk_FC[2];
            start = obj->unk_7C;
            break;
    }
    switch (obj->unk_84) {
        case 0:
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
            ((Object *)obj->unk_190)->unk_FC[0] = obj->unk_FC[0];
            ((Object *)obj->unk_190)->unk_FC[1] = obj->unk_FC[1];
            ((Object *)obj->unk_190)->unk_FC[2] = obj->unk_FC[2];
            delay = obj->unk_50;
            obj->unk_88 = 0;
            obj->unk_C0 = 1;
            obj->unk_74 = obj->unk_FC[0];
            obj->unk_78 = obj->unk_FC[1];
            obj->unk_7C = obj->unk_FC[2];
            obj->unk_38 = obj->unk_38 / 15.0f * 100.0f;
            obj->unk_3C = obj->unk_3C / 15.0f * 100.0f;
            if (delay > 0) {
                obj->unk_84 = 1;
                obj->unk_50 = delay / 15.0f * 100.0f;
            } else {
                obj->unk_84 = 2;
            }
            break;
        case 1:
            if (obj->unk_50 > 0) {
                obj->unk_50 -= D_800A9528;
            } else {
                obj->unk_84 = 2;
            }
            break;
        case 2:
            if (obj->unk_30 > 0 && (side == 0 || side == -2 || side == -3)) {
                crushes = TRUE;
            }
            obj->unk_88 += D_800A9528;
            if (obj->unk_88 >= obj->unk_3C && (obj->unk_80 == D_800BD2D0->unk_80 || obj->unk_80 == -1)) {
                obj->unk_84 = 3;
                obj->unk_70 = 0;
                ((Object *)obj->unk_190)->unk_90 = 1;
            }
            break;
        case 3:
            if (obj->unk_30 > 0 && (side == 0 || side == 1 || side == 2 || side == -2)) {
                crushes = TRUE;
            }
            if (contact == 0 || contact == 1) {
                carries = TRUE;
            }
            prev = *pos;
            *vel = (s32)obj->unk_40 * 10.0f;
            Obj_ApplyVelocity(obj);
            moved = prev - *pos;
            if (moved < 0) {
                moved = -moved;
            }
            obj->unk_70 += moved;
            if (obj->unk_70 >= obj->unk_34 || obj->unk_34 - obj->unk_70 <= 2.0f * D_800BD2D0->unk_128) {
                snap = 2;
                if ((s32)obj->unk_40 < 0) {
                    snap = 1;
                }
            }
            if (obj->unk_70 >= obj->unk_34) {
                if ((s32)obj->unk_40 < 0) {
                    *pos = start - obj->unk_34;
                } else {
                    *pos = start + obj->unk_34;
                }
                obj->unk_84 = 4;
                obj->unk_88 = 0;
                ((Object *)obj->unk_190)->unk_90 = 0;
            }
            ((Object *)obj->unk_190)->unk_FC[0] = obj->unk_FC[0];
            ((Object *)obj->unk_190)->unk_FC[1] = obj->unk_FC[1];
            ((Object *)obj->unk_190)->unk_FC[2] = obj->unk_FC[2];
            break;
        case 4:
            if (obj->unk_30 > 0 && (side == 0 || side == -2 || side == -3)) {
                crushes = TRUE;
            }
            obj->unk_88 += D_800A9528;
            if (obj->unk_88 >= obj->unk_38) {
                obj->unk_84 = 5;
                obj->unk_70 = 0;
                ((Object *)obj->unk_190)->unk_90 = 1;
            }
            break;
        case 5:
            if (obj->unk_30 > 0 && (side == 0 || side == 1 || side == 3 || side == -3)) {
                crushes = TRUE;
            }
            if (contact == 0 || contact == 2) {
                carries = TRUE;
            }
            prev = *pos;
            *vel = obj->unk_44 * 10.0f;
            Obj_ApplyVelocity(obj);
            moved = prev - *pos;
            if (moved < 0) {
                moved = -moved;
            }
            obj->unk_70 += moved;
            if (obj->unk_70 >= obj->unk_34 || obj->unk_34 - obj->unk_70 <= 2.0f * D_800BD2D0->unk_128) {
                snap = 4;
                if (obj->unk_44 < 0) {
                    snap = 3;
                }
            }
            if (obj->unk_70 >= obj->unk_34) {
                *pos = start;
                obj->unk_84 = 2;
                obj->unk_88 = 0;
                ((Object *)obj->unk_190)->unk_90 = 0;
            }
            ((Object *)obj->unk_190)->unk_FC[0] = obj->unk_FC[0];
            ((Object *)obj->unk_190)->unk_FC[1] = obj->unk_FC[1];
            ((Object *)obj->unk_190)->unk_FC[2] = obj->unk_FC[2];
            break;
    }
    if (*vel != 0.0f) {
        x = D_800BD2D0->unk_FC[0];
        y = D_800BD2D0->unk_FC[1];
        z = D_800BD2D0->unk_FC[2];
        func_8000B75C(D_800BD2D0);
        if (Obj_PushOutOfBox(D_800BD2D0, obj)) {
            if (crushes && D_800C818C == 0 && !Obj_TakeDamage(NULL, D_800BD2D0, obj->unk_30)) {
                CRUSH_PLAYER();
            }
            switch (snap) {
                case 1:
                    *pos = (start - obj->unk_34) + 2.0f * D_800BD2D0->unk_128;
                    break;
                case 2:
                    *pos = (start + obj->unk_34) - 2.0f * D_800BD2D0->unk_128;
                    break;
                case 3:
                    *pos = start + 2.0f * D_800BD2D0->unk_128;
                    break;
                case 4:
                    *pos = start - 2.0f * D_800BD2D0->unk_128;
                    break;
            }
            if (carries) {
                switch (obj->unk_2C) {
                    case 0:
                        D_800BD2D0->unk_FC[0] += *vel * D_800A9528 / 100.0f;
                        break;
                    case 1:
                        D_800BD2D0->unk_FC[1] += *vel * D_800A9528 / 100.0f;
                        break;
                    case 2:
                        D_800BD2D0->unk_FC[2] += *vel * D_800A9528 / 100.0f;
                        break;
                }
            }
        }
        D_800BD2D0->unk_FC[0] = x;
        D_800BD2D0->unk_FC[1] = y;
        D_800BD2D0->unk_FC[2] = z;
    }
    if (D_800BCC74 == (s32)obj && crushes && D_800C818C == 0 && !Obj_TakeDamage(NULL, D_800BD2D0, obj->unk_30)) {
        CRUSH_PLAYER();
    }
    if (D_800BD2D0->unk_B4 <= 0) {
        obj->unk_170 = Obj_NoOp;
    }
}
#else
INCLUDE_ASM("src/game/tu_0A450", MovingTrap_Update);
#endif

/* Leaves the current area: frees its resources and those of the players and effects. */
void func_8000F0D8(void) {
    D_800A8684 = 1;
    gIconTable[SLOT_HUD_ITEM] = 0;
    func_8001B010();
    func_800376F0(D_800BCC58);
    DelayLoop();
    Resource_FreeTag(D_800BCC58 + 0x11);
    gItemModelActors[0]->unk_188 = NULL;
    gItemModelActors[1]->unk_188 = NULL;
    gItemModelActors[2]->unk_188 = NULL;
    gItemModelActors[3]->unk_188 = NULL;
    gItemModelActors[4]->unk_188 = NULL;
    gItemModelActors[5]->unk_188 = NULL;
    gItemModelActors[6]->unk_188 = NULL;
    gItemModelActors[7]->unk_188 = NULL;
    gItemModelActors[8]->unk_188 = NULL;
    gItemModelActors[9]->unk_188 = NULL;
    gItemModelActors[10]->unk_188 = NULL;
    Resource_FreeTag(4);
    Resource_FreeTag(9);
    Resource_FreeTag(7);
    Resource_FreeTag(5);
    Resource_FreeTag(10);
    Resource_FreeTag(8);
    Resource_FreeTag(6);
    Resource_FreeTag(1);
    Resource_FreeTag(14);
    Resource_FreeTag(15);
}

/* Moves the HUD (type 9) to the last update pass and stops the object of type 6. */
void func_8000F208(void) {
    Object *obj;

    obj = Obj_FindType(9, NULL);
    if (obj != NULL) {
        obj->priority = 15;
    }
    obj = Obj_FindType(6, NULL);
    if (obj != NULL) {
        obj->unk_170 = Obj_NoOp;
        obj->update = Obj_NoOp;
    }
}

/* Resets the per-area state before a level is loaded. */
void func_8000F264(void) {
    s32 i;

    D_800BDE10 = 0;
    D_800BDB2C = 0;
    gGenObjCameraCount = 0;
    D_800BCCA4 = NULL;
    gWarpInCount = 0;
    D_800BDD50 = 1;
    gThrownObject = 0;
    gDialogVars.unk_70 = -1;
    gCameraFov = 45.0f;
    memset((char *)gDialogVars.unk_C, 0, sizeof(gDialogVars.unk_C));
    gDialogVars.unk_74 = -1;
    gDialogVars.unk_78 = -1;
    gDialogVars.unk_7C = 0;
    gDialogVars.unk_8C = -1;
    gDialogVars.unk_90 = 0;
    gIconTable[SLOT_GAME_OVER] = 0;
    gIconTable[SLOT_GAME_OVER + 1] = 0;
    D_800BDCDC = 0;
    D_8017A8E0 = 0;
    D_800A9528 = 0;
    D_80145EEC = 0;
    D_801460E8 = 0;
    gTriggerCount = 0;
    D_800BD2E4 = 0;
    D_800BCC8C = 0;
    D_800BD364 = 0;
    D_800BCCAC = 0;
    D_800BD2EC = 0;
    D_800BCCB4 = 0;
    D_800BD2D8 = 0;
    D_800BDD18 = 0;
    memset((char *)gTriggers, 0, sizeof(gTriggers));
    memset((char *)D_800BDA98, 0, 0x28);
    gSectorMax = 0;
    memset((char *)gSectors, 0, 32 * sizeof(Unk_800BD6C8));
    func_80065E6C();
    for (i = 7; i >= 0; i--) {
        D_800BDD5C[i + 1] = 0;
    }
    D_800B5410 = -1500;
}

/* Per-frame function of a target in the Mnemosyne fight (mojo kind 0x4A, "MNTARGT1-6"; unk_2C:
 * its number): when broken it advances gDialogVars.unk_94 (at steps 9, 12, 15 and 18 the boss is
 * hurt) and falls with a random spin, bouncing on the floor at -900; it is the aim target
 * D_800BDEA0 while the fight is at its step. */
void MnemTarget_Update(Object *obj) {
    s32 falling = FALSE;
    s32 spin;
    f32 bounce;

    obj->unk_B0 = Vec3_Distance(obj->unk_FC, D_800BD2D0->unk_FC);
    if (obj->unk_7C != obj->unk_B4 && obj->unk_B4 <= 0) {
        gDialogVars.unk_94++;
        switch (gDialogVars.unk_94) {
            case 9:
            case 12:
            case 15:
            case 18:
                if (!Obj_TakeDamage(D_800BD2D0, gBoss, gBoss->unk_B8 / 4 + 4)) {
                    Mnem_Hurt(gBoss);
                }
                falling = TRUE;
                break;
            default:
                falling = TRUE;
                break;
        }
    }
    obj->unk_7C = obj->unk_B4;
    switch (gDialogVars.unk_94) {
        case 7:
            if (obj->unk_2C == 1) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 8:
            if (obj->unk_2C == 2) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 10:
            if (obj->unk_2C == 3) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 11:
            if (obj->unk_2C == 4) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 13:
            if (obj->unk_2C == 5) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 14:
            if (obj->unk_2C == 6) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 16:
            if (obj->unk_2C == 7) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 17:
            if (obj->unk_2C == 8) {
                D_800BDEA0 = (s32)obj;
            }
            break;
        case 19:
            gDialogVars.unk_94 = 20;
            D_800BDEA0 = 0;
            break;
    }
    switch (obj->unk_30) {
        case 0:
            if (falling) {
                obj->unk_30 = 1;
                obj->unk_34 = RandRange(-0x400, 0x400);
                obj->unk_38 = obj->unk_34 >> 1;
                obj->accel[1] = -1500.0f;
            }
            break;
        case 1:
            Obj_ApplyAccel(obj);
            Obj_ApplyVelocity(obj);
            obj->unk_4 += obj->unk_34;
            obj->unk_8 += obj->unk_38;
            if (obj->unk_FC[1] <= -900.0f) {
                bounce = -(obj->vel[1] / 2.0f);
                obj->unk_FC[1] = -899.0f;
                obj->vel[1] = bounce;
                if (bounce < 50.0f) {
                    obj->unk_170 = func_8000F6D0;
                    obj->accel[1] = obj->vel[1] = 0.0f;
                }
                spin = obj->vel[1] * 5.0f;
                if (spin > 0) {
                    obj->unk_34 = RandRange(-spin, spin);
                    obj->unk_38 = obj->unk_34 >> 2;
                } else {
                    obj->unk_34 = 0;
                    obj->unk_38 = 0;
                }
            }
            break;
    }
}

/* Per-frame function of a fallen target: hidden while the player is within 1000. */
void func_8000F6D0(Object *obj) {
    if (Vec3_Distance(obj->unk_FC, D_800BD2D0->unk_FC) < 1000.0f) {
        obj->unk_18 = 0;
    } else {
        obj->unk_18 = 255;
    }
}

/* Per-frame function of a spout in the Mnemosyne fight (mojo kind 0x49, "MNSPOUT1-4"; unk_2C:
 * its number): fires at the boss when gDialogVars.unk_94 reaches 9, 12, 15 or 18 (spouts 1-4),
 * then after 80 frames advances the fight and lets the boss resume. */
void MnemSpout_Update(Object *obj) {
    Object *shot;

    obj->unk_B0 = Vec3_Distance(obj->unk_FC, D_800BD2D0->unk_FC);
    switch (gDialogVars.unk_94) {
        case 9:
            if (obj->unk_2C == 1 && obj->unk_30 == 0) {
                obj->unk_30 = 1;
            }
            break;
        case 12:
            if (obj->unk_2C == 2 && obj->unk_30 == 0) {
                obj->unk_30 = 1;
            }
            break;
        case 15:
            if (obj->unk_2C == 3 && obj->unk_30 == 0) {
                obj->unk_30 = 1;
            }
            break;
        case 18:
            if (obj->unk_2C == 4 && obj->unk_30 == 0) {
                obj->unk_30 = 1;
            }
            break;
    }
    switch (obj->unk_30) {
        case 0:
            break;
        case 1:
            obj->unk_34 = (s32)ParticleGen_Create(8, 0, 0, 150, 3, 0, obj, gBoss, 3500, 50, 1000, NULL, 30);
            Audio_PlaySfxAt(0xE, 2, 7000.0f, obj->unk_FC, 0);
            obj->unk_30 = 2;
            break;
        case 2:
            shot = (Object *)obj->unk_34;
            if (D_800BDE08 - shot->unk_64 > 80) {
                shot->unk_68 = 3;
                gDialogVars.unk_94++;
                gBoss->unk_170 = Mnem_Resume;
                obj->unk_170 = Obj_NoOp;
            }
            break;
    }
}

/* Per-frame function of a door of the Mnemosyne arena (mojo kind 0x48, "MNDOOR1-4"; unk_2C: 1-4,
 * unk_190: its sound emitter): once gDialogVars.unk_94 reaches 3 it waits 30 frames, then (door 1
 * starting the effect in unk_38) slides outwards 2300 units, advancing the fight; once unk_94
 * reaches 20 it snaps back to its end position with sound 0x5C. */
void MnemDoor_Update(Object *obj) {
    f32 offset[3] = { -14.0f, -1263.0f, -23.0f };
    s32 state = obj->unk_30;

    switch (state) {
        case 0:
            if (gDialogVars.unk_94 >= 3) {
                Audio_PlaySfxAt(0x1A, 1, 7000.0f, gBoss->unk_FC, 0);
                state = 1;
                obj->unk_34 = D_800BDE08;
            }
            break;
        case 1:
            if (gDialogVars.unk_94 >= 20) {
                if (obj->unk_2C == 1) {
                    obj->unk_38 = (s32)ParticleGen_Create(0x4E, (s32)offset, 0, 150, 10, 2, (Object *)0x47E, NULL,
                                                     300, 200, 1000, (void *)8, 4);
                }
                state = 3;
            } else if (D_800BDE08 - obj->unk_34 > 30) {
                if (obj->unk_2C == 1) {
                    obj->unk_38 = (s32)ParticleGen_Create(0x4E, (s32)offset, 0, 150, 10, 2, NULL, NULL, 300, 200,
                                                     1000, (void *)8, 4);
                }
                obj->unk_34 = 0;
                state = 2;
            }
            break;
        case 2:
            obj->unk_34 += 20;
            if (obj->unk_34 > 2300) {
                state = 4;
                gDialogVars.unk_94++;
            }
            if (obj->unk_190 != 0) {
                ((Object *)obj->unk_190)->unk_90 = 1;
            }
            if (obj->unk_2C == 1) {
                ((Object *)obj->unk_38)->unk_38 += 10;
            }
            switch (obj->unk_2C) {
                case 1:
                    obj->unk_FC[0] -= 20.0f;
                    break;
                case 2:
                    obj->unk_FC[2] -= 20.0f;
                    break;
                case 3:
                    obj->unk_FC[0] += 20.0f;
                    break;
                case 4:
                    obj->unk_FC[2] += 20.0f;
                    break;
            }
            break;
        case 3:
            switch (obj->unk_2C) {
                case 1:
                    obj->unk_FC[0] = -2300.0f;
                    break;
                case 2:
                    obj->unk_FC[2] = 2300.0f;
                    break;
                case 3:
                    obj->unk_FC[0] = 2300.0f;
                    break;
                case 4:
                    obj->unk_FC[2] = -2300.0f;
                    break;
            }
            obj->unk_170 = Obj_NoOp;
            if (obj->unk_190 != 0) {
                ((Object *)obj->unk_190)->unk_90 = 0;
                ((Object *)obj->unk_190)->destroy((Object *)obj->unk_190);
            }
            Audio_PlaySfxAt(0x5C, 2, 7000.0f, obj->unk_FC, 0);
            break;
    }
    obj->unk_30 = state;
}

/* Per-frame function of a water column in the Mnemosyne fight (mojo kind 0x47, "MNGWATR1-6";
 * unk_2C: 1-14): at fight steps 8, 9, 11, 12, 14, 15 and 17 the next two columns start in turn
 * (gDialogVars.unk_98 counts the started ones), each growing to 26880 in x scale over 26 frames
 * with sound 0x15. */
/* NON_MATCHING: cross-jumping of the sound calls differs (step 8 keeps its own call) */
#ifdef NON_MATCHING
void MnemWater_Update(Object *obj) {
    switch (gDialogVars.unk_94) {
        case 8:
            if ((obj->unk_2C == 1 && gDialogVars.unk_98 == 0) || (obj->unk_2C == 2 && gDialogVars.unk_98 == 1)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
        case 9:
            if ((obj->unk_2C == 3 && gDialogVars.unk_98 == 2) || (obj->unk_2C == 4 && gDialogVars.unk_98 == 3)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
        case 11:
            if ((obj->unk_2C == 5 && gDialogVars.unk_98 == 4) || (obj->unk_2C == 6 && gDialogVars.unk_98 == 5)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
        case 12:
            if ((obj->unk_2C == 7 && gDialogVars.unk_98 == 6) || (obj->unk_2C == 8 && gDialogVars.unk_98 == 7)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
        case 14:
            if ((obj->unk_2C == 9 && gDialogVars.unk_98 == 8) || (obj->unk_2C == 10 && gDialogVars.unk_98 == 9)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
        case 15:
            if ((obj->unk_2C == 11 && gDialogVars.unk_98 == 10) ||
                (obj->unk_2C == 12 && gDialogVars.unk_98 == 11)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
        case 17:
            if ((obj->unk_2C == 13 && gDialogVars.unk_98 == 12) ||
                (obj->unk_2C == 14 && gDialogVars.unk_98 == 13)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_30 = 1;
            }
            break;
    }
    if (obj->unk_30 == 1) {
        switch (obj->unk_2C) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
                break;
        }
        obj->scale[0] += 1024.0f;
        if (obj->scale[0] > 26880.0f) {
            obj->unk_34++;
            if (obj->unk_34 > 25) {
                obj->scale[0] = 26880.0f;
                gDialogVars.unk_98++;
                obj->unk_170 = Obj_NoOp;
            }
        }
    }
}
#else
INCLUDE_ASM("src/game/tu_0A450", MnemWater_Update);
#endif

/* Subtracts `damage` from the health unk_B4, down to 0. */
void func_8000FF98(Object *obj, s32 damage) {
    obj->unk_B4 -= damage;
    if (obj->unk_B4 < 0) {
        obj->unk_B4 = 0;
    }
}

/* Stick quadrant (0..3 counterclockwise from angle 0) of a 16-bit stick angle, -1 outside. */
#define STICK_QUADRANT(q, angle)                    \
    if (IN_RANGE(angle, 0, 0x4000)) {               \
        q = 0;                                      \
    } else if (IN_RANGE(angle, 0x4000, 0x8000)) {   \
        q = 1;                                      \
    } else if (IN_RANGE(angle, 0x8000, 0xC000)) {   \
        q = 2;                                      \
    } else if (IN_RANGE(angle, 0xC000, 0x10000)) {  \
        q = 3;                                      \
    } else {                                        \
        q = -1;                                     \
    }

/* Per-frame function of a player sliding down a slope: until it reaches flat ground
 * (D_800A86AC) the slope pushes it (gravity minus 1.1 times its component along the floor
 * normal); then it plays its walk or run animation by stick strength until the stick leaves
 * the quadrant it held when the slide started (D_800BC9AC) or is released, and gets its
 * normal per-frame function back. */
/* NON_MATCHING: velocity and position loads and stores are scheduled differently */
#ifdef NON_MATCHING
void Player_Slide(Object *obj) {
    s32 cancel = FALSE;
    s32 quadrant;
    s32 angle;
    s32 landed;
    s32 speed;
    f32 accel[3];
    f32 push[3];

    if (obj->unk_170 != Player_Slide) {
        obj->unk_170 = Player_Slide;
        D_800A86B4 = iatan2(gContStickX[0], gContStickY[0]);
        D_800A86B0 = 0;
        D_800A86AC = 0;
        D_800A86B8 = obj->unk_44;
        STICK_QUADRANT(D_800BC9AC, D_800A86B4);
        return;
    }
    if (D_800A86B0 == 0) {
        obj->unk_44 = isqrt(gContStickX[0] * gContStickX[0] + gContStickY[0] * gContStickY[0]);
        if (obj->unk_44 > 20) {
            angle = iatan2(gContStickX[0], gContStickY[0]);
            STICK_QUADRANT(quadrant, angle);
            if (quadrant != D_800BC9AC) {
                D_800A86B0 = 1;
            }
        } else {
            D_800A86B0 = 1;
        }
    }
    Obj_SavePos(obj);
    if (D_800A86AC != 0) {
        switch (obj->unk_10) {
            case 1:
            case 2:
                Hercules_Jump(obj);
                if (cancel) {
                    obj->vel[0] = obj->vel[2] = 0.0f;
                    func_80025A6C(obj);
                    obj->unk_40 = 0;
                    obj->unk_170 = Hercules_Update;
                    return;
                }
                speed = obj->unk_44;
                if (speed >= 6) {
                    if (speed > 60) {
                        func_8003FF54(obj, 0x159, speed * 4);
                    } else if (speed > 30) {
                        if (obj->unk_A8 == 0x157 || obj->unk_A8 == 0x176) {
                            func_80040014(obj, 0x158, speed * 8, 2, 1.0f);
                        } else {
                            func_8003FF54(obj, 0x158, speed * 8);
                        }
                    } else if (obj->unk_A8 == 0x156) {
                        if (obj->unk_48 == -4) {
                            ModelActor_RestartAnim(obj, 0x176, speed * 13);
                        } else {
                            ModelActor_RestartAnim(obj, 0x157, speed * 13);
                        }
                    } else if (obj->unk_48 == -4) {
                        func_8003FF54(obj, 0x176, speed * 13);
                    } else {
                        func_8003FF54(obj, 0x157, speed * 13);
                    }
                } else {
                    func_8003FF54(obj, 0x156, 0x100);
                }
                ModelActor_AnimLoop(obj);
                if (D_800A86B0 != 0 || cancel) {
                    obj->unk_40 = 0;
                    obj->unk_170 = Hercules_Update;
                }
                break;
            case 3:
            case 4:
                Iolaus_Jump(obj);
                if (cancel) {
                    obj->vel[0] = obj->vel[2] = 0.0f;
                    func_80025A6C(obj);
                    obj->unk_40 = 0;
                    obj->unk_170 = Iolaus_Update;
                    return;
                }
                speed = obj->unk_44;
                if (speed >= 6) {
                    if (speed > 60) {
                        func_8003FF54(obj, 0x7C, speed * 4);
                    } else if (speed > 25) {
                        if (obj->unk_A8 == 0x7D) {
                            func_80040014(obj, 0x79, speed * 8, 2, 1.0f);
                        } else {
                            func_8003FF54(obj, 0x79, speed * 8);
                        }
                    } else if (obj->unk_A8 == 0x73) {
                        ModelActor_RestartAnim(obj, 0x7D, speed * 19);
                    } else {
                        func_8003FF54(obj, 0x7D, speed * 19);
                    }
                } else {
                    func_8003FF54(obj, 0x73, 0x100);
                }
                ModelActor_AnimLoop(obj);
                if (D_800A86B0 != 0) {
                    obj->unk_40 = 0;
                    obj->unk_170 = Iolaus_Update;
                }
                break;
            case 5:
                Serena_Jump(obj);
                if (cancel) {
                    obj->vel[0] = obj->vel[2] = 0.0f;
                    func_80025A6C(obj);
                    obj->unk_40 = 0;
                    obj->unk_170 = Serena_Update;
                    return;
                }
                speed = obj->unk_44;
                if (speed >= 6) {
                    if (speed > 50) {
                        func_8003FF54(obj, 0x61, speed * 8);
                    } else if (speed > 20) {
                        if (obj->unk_A8 == 0x60) {
                            func_80040014(obj, 0x61, speed * 12, 2, 1.0f);
                        } else {
                            func_8003FF54(obj, 0x61, speed * 12);
                        }
                    } else if (obj->unk_A8 == 0x62) {
                        ModelActor_RestartAnim(obj, 0x60, speed * 26);
                    } else {
                        func_8003FF54(obj, 0x60, speed * 26);
                    }
                } else {
                    func_8003FF54(obj, 0x62, 0x100);
                }
                ModelActor_AnimLoop(obj);
                if (D_800A86B0 != 0) {
                    obj->unk_40 = 0;
                    obj->unk_170 = Serena_Update;
                }
                break;
        }
    } else {
        ModelActor_AnimOnce(obj);
        accel[0] = 0.0f;
        accel[2] = 0.0f;
        accel[1] = -7000.0f;
        Vec3_Scale(push, obj->unk_13C, Vec3_Dot(accel, obj->unk_13C) * -1.1);
        Vec3_Add(accel, accel, push);
        if (accel[1] >= 0.0) {
            accel[1] = -7000.0f;
        }
        obj->vel[0] += accel[0] * gDeltaTime;
        obj->vel[1] += accel[1] * gDeltaTime;
        obj->vel[2] += accel[2] * gDeltaTime;
        obj->vel[0] = gDeltaTime * obj->vel[0];
        obj->vel[1] = gDeltaTime * obj->vel[1];
        obj->vel[2] = gDeltaTime * obj->vel[2];
        obj->unk_FC[1] += obj->vel[1];
        obj->unk_FC[0] += obj->vel[0];
        obj->unk_FC[2] += obj->vel[2];
        func_80025A6C(obj);
        gFloorY = obj->unk_138;
        obj->vel[0] /= gDeltaTime;
        obj->vel[1] /= gDeltaTime;
        obj->vel[2] /= gDeltaTime;
        landed = Obj_MoveAndLand(obj, 0);
        obj->unk_138 = gFloorY;
        obj->unk_13C[0] = gFloorNormal[0];
        obj->unk_13C[1] = gFloorNormal[1];
        obj->unk_13C[2] = gFloorNormal[2];
        if (!landed && gFloorObject == NULL) {
            obj->unk_13C[0] = 0.0f;
            obj->unk_13C[1] = 0.0f;
            obj->unk_13C[2] = 0.0f;
        } else {
            obj->unk_FC[1] = gFloorY;
            if (gFloorObject == NULL || obj->unk_13C[1] >= 0.8) {
                D_800A86AC = 1;
            }
        }
    }
}
#else
INCLUDE_ASM("src/game/tu_0A450", Player_Slide);
#endif

/* Hits `target` (a player) from `obj` when it is alive and within 450: 360 damage through
 * Obj_TakeDamage, else the hit reaction of its player type; plays sound 0x1A on a hit at most
 * every 5 frames (unk_DC). */
void func_80010800(Object *obj, Object *target) {
    s32 health;
    s32 hit;

    if (target->unk_B4 > 0 && D_800C818C == 0 && Obj_Distance(obj, target, 1, 0) < 450) {
        health = target->unk_B4;
        target->unk_28 = 170;
        target->unk_30 = 30;
        if (Obj_TakeDamage(obj, target, 360)) {
            target->unk_28 = 0;
            return;
        }
        switch (target->unk_10) {
            case 1:
            case 2:
                hit = Hercules_TakeHit(obj, target, health);
                break;
            case 3:
            case 4:
                hit = Iolaus_TakeHit(obj, target, health);
                break;
            case 5:
                hit = Serena_TakeHit(obj, target, health);
                break;
        }
        if (hit && obj->unk_DC == 0) {
            Audio_PlaySfxAt(0x1A, 1, 0.0f, NULL, 0);
            obj->unk_DC = 5;
        }
    }
}

/* Game over (per-frame function of the dead player): stops rumble and sound, frees the HUD
 * pictures and loads the game-over picture; the screen fades to black (Hud_Update) and
 * after 120 frames the game restarts in area 0x2C. */
void GameOver_Update(Object *obj) {
    if (gIconTable[SLOT_GAME_OVER] == 0) {
        Rumble_SendCmd(5, 0);
        gCameraFov = 45.0f;
        Audio_SendCmd(4, 0);
        D_800BDE10 = 1;
        D_800A86BC = 0;
        obj->unk_170 = GameOver_Update;
        Resource_FreeTag(3);
        DelayLoop();
        free(D_801525A4);
        SetAllocTag(3);
        gIconTable[SLOT_GAME_OVER] = Resource_Load(RES(0x42D, 0x40F));
        gIconTable[SLOT_GAME_OVER + 1] = Resource_Load(RES(0x42C, 0x40E));
        Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_GAME_OVER + 1]), 0);
        SetAllocTag(1);
    }
    if (D_800A86BC > 110) {
        SetClearColor(0, 0, 0);
    }
    if (D_800A86BC++ > 120) {
        Items_Reset();
        D_800BDE10 = 0;
        Resource_FreeTag(3);
        DelayLoop();
        DelayLoop();
        func_8000CAC8();
        D_800BD2D0 = NULL;
        func_80026940();
        D_800A8680 = 1;
        Area_Enter(0x2C, 1);
    }
}

/* Does nothing. */
void func_80010AB8(void) {
}

/* Puts the player at warp-in point `id` (with its path) and selects the camera of that point;
 * without one the camera follows the player. */
void Player_WarpTo(s32 id) {
    Object *point;
    Object *cam;
    s32 i;

    Player_GiveControl(D_800BD2D0);
    for (i = 0; i < gWarpInCount; i++) {
        point = gWarpInPoints[i];
        if (point->unk_30 == id) {
            D_800BD2D0->unk_FC[0] = point->unk_FC[0];
            D_800BD2D0->unk_FC[1] = point->unk_FC[1];
            D_800BD2D0->unk_FC[2] = point->unk_FC[2];
            D_800BD2D0->unk_138 = point->unk_FC[1];
            D_800BD2D0->unk_8 = point->unk_8;
            D_800BD2D0->vel[1] = 0.0f;
            if (point->unk_38 > 0) {
                switch (D_800BD2D0->unk_10) {
                    case 1:
                    case 2:
                        D_800BD2D0->unk_5C = 0;
                        D_800BD2D0->unk_60 = point->unk_38 - 1;
                        D_800BD2D0->unk_170 = Hercules_WalkPath;
                        break;
                    case 3:
                    case 4:
                        D_800BD2D0->unk_8C = 0;
                        D_800BD2D0->unk_5C = point->unk_38 - 1;
                        D_800BD2D0->unk_170 = Iolaus_WalkPath;
                        break;
                    case 5:
                        D_800BD2D0->unk_8C = 0;
                        D_800BD2D0->unk_5C = point->unk_38 - 1;
                        D_800BD2D0->unk_170 = Serena_WalkPath;
                        break;
                }
            }
            break;
        }
    }
    if (point != NULL) {
        for (i = 0; i < gGenObjCameraCount; i++) {
            cam = gGenObjCameras[i];
            if (id == cam->unk_2C) {
                switch (cam->unk_30) {
                    case 0:
                        Camera_SetMode(gCamera, 12, 0);
                        break;
                    case 1:
                        D_800BCCA4 = cam;
                        D_800BDD20 = D_800BD2D0;
                        gCamera->unk_2C = (s32)D_800BD2D0;
                        gCamera->unk_80 = (s32)cam;
                        gCamera->unk_34 = 0;
                        Camera_SetMode(gCamera, 10, 0);
                        break;
                }
                break;
            }
        }
    }
    if (D_800BCCA4 == NULL) {
        D_800BDDB0 = 0;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
    } else {
        D_800BDD50 = 0;
    }
}

/* Loads the icon of `item` (an image and its TLUT) into gIconTable[slot] and [slot + 1] and
 * makes the TLUT opaque; items without an icon of their own share one. */
void Item_LoadIcon(s32 slot, s32 item) {
    s32 unused[2];
    s32 opaque = TRUE;

    switch (item) {
        case 0x0:
            gIconTable[slot] = Resource_Load(RES(0x55E, 0x53F));
            gIconTable[slot + 1] = Resource_Load(RES(0x55D, 0x53E));
            break;
        case 0x4:
            gIconTable[slot] = Resource_Load(RES(0x523, 0x505));
            gIconTable[slot + 1] = Resource_Load(RES(0x522, 0x504));
            break;
        case 0x5:
            gIconTable[slot] = Resource_Load(RES(0x571, 0x552));
            gIconTable[slot + 1] = Resource_Load(RES(0x570, 0x551));
            break;
        case 0x6:
            gIconTable[slot] = Resource_Load(RES(0x55C, 0x53D));
            gIconTable[slot + 1] = Resource_Load(RES(0x55B, 0x53C));
            break;
        case 0x7:
            gIconTable[slot] = Resource_Load(RES(0x5A0, 0x581));
            gIconTable[slot + 1] = Resource_Load(RES(0x59F, 0x580));
            break;
        case 0x8:
            gIconTable[slot] = Resource_Load(RES(0x594, 0x575));
            gIconTable[slot + 1] = Resource_Load(RES(0x593, 0x574));
            break;
        case 0x1C:
            gIconTable[slot] = Resource_Load(RES(0x520, 0x502));
            gIconTable[slot + 1] = Resource_Load(RES(0x51F, 0x501));
            break;
        case 0x44:
            gIconTable[slot] = Resource_Load(RES(0x54F, 0x530));
            gIconTable[slot + 1] = Resource_Load(RES(0x54E, 0x52F));
            break;
        case 0x1E:
            gIconTable[slot] = Resource_Load(RES(0x551, 0x532));
            gIconTable[slot + 1] = Resource_Load(RES(0x550, 0x531));
            break;
        case 0x3F:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x40:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x46:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x13:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x23:
            gIconTable[slot] = Resource_Load(RES(0x559, 0x53A));
            gIconTable[slot + 1] = Resource_Load(RES(0x558, 0x539));
            break;
        case 0x15:
        case 0x16:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x17:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x18:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x19:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x1A:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x1B:
        case 0x35:
        case 0x36:
        case 0x3A:
        case 0x41:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x42:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x43:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x45:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x47:
            gIconTable[slot] = Resource_Load(RES(0x53D, 0x51E));
            gIconTable[slot + 1] = Resource_Load(RES(0x53C, 0x51D));
            break;
        case 0x48:
            gIconTable[slot] = Resource_Load(RES(0x534, 0x515));
            gIconTable[slot + 1] = Resource_Load(RES(0x533, 0x514));
            break;
        case 0x49:
            gIconTable[slot] = Resource_Load(RES(0x537, 0x518));
            gIconTable[slot + 1] = Resource_Load(RES(0x536, 0x517));
            break;
        case 0x4A:
            gIconTable[slot] = Resource_Load(RES(0x53A, 0x51B));
            gIconTable[slot + 1] = Resource_Load(RES(0x539, 0x51A));
            break;
        case 0x1F:
        case 0x39:
        case 0x4B:
        case 0x4C:
        case 0x4D:
        case 0x4E:
        case 0x4F:
        case 0x50:
        case 0x51:
        case 0x52:
        case 0x53:
        case 0x54:
        case 0x55:
        case 0x56:
        case 0x57:
        case 0x58:
        case 0x59:
        case 0x5A:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x20:
            gIconTable[slot] = Resource_Load(RES(0x59D, 0x57E));
            gIconTable[slot + 1] = Resource_Load(RES(0x59C, 0x57D));
            break;
        case 0x21:
            gIconTable[slot] = Resource_Load(RES(0x540, 0x521));
            gIconTable[slot + 1] = Resource_Load(RES(0x53F, 0x520));
            break;
        case 0x22:
            gIconTable[slot] = Resource_Load(RES(0x527, 0x509));
            gIconTable[slot + 1] = Resource_Load(RES(0x526, 0x508));
            break;
        case 0x2F:
            gIconTable[slot] = Resource_Load(RES(0x58F, 0x570));
            gIconTable[slot + 1] = Resource_Load(RES(0x58E, 0x56F));
            break;
        case 0x2E:
            gIconTable[slot] = Resource_Load(RES(0x58F, 0x570));
            gIconTable[slot + 1] = Resource_Load(RES(0x58E, 0x56F));
            break;
        case 0x30:
            gIconTable[slot] = Resource_Load(RES(0x574, 0x555));
            gIconTable[slot + 1] = Resource_Load(RES(0x573, 0x554));
            break;
        case 0x38:
            gIconTable[slot] = Resource_Load(RES(0x58C, 0x56D));
            gIconTable[slot + 1] = Resource_Load(RES(0x58B, 0x56C));
            break;
        case 0x14:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x31:
            gIconTable[slot] = Resource_Load(RES(0x59A, 0x57B));
            gIconTable[slot + 1] = Resource_Load(RES(0x599, 0x57A));
            break;
        case 0x32:
            gIconTable[slot] = Resource_Load(RES(0x597, 0x578));
            gIconTable[slot + 1] = Resource_Load(RES(0x596, 0x577));
            break;
        case 0x33:
            gIconTable[slot] = Resource_Load(RES(0x5A6, 0x587));
            gIconTable[slot + 1] = Resource_Load(RES(0x5A5, 0x586));
            break;
        case 0x34:
            gIconTable[slot] = Resource_Load(RES(0x5A3, 0x584));
            gIconTable[slot + 1] = Resource_Load(RES(0x5A2, 0x583));
            break;
        case 0x2A:
            gIconTable[slot] = Resource_Load(RES(0x51A, 0x4FC));
            gIconTable[slot + 1] = Resource_Load(RES(0x519, 0x4FB));
            break;
        case 0x2B:
            gIconTable[slot] = Resource_Load(RES(0x566, 0x547));
            gIconTable[slot + 1] = Resource_Load(RES(0x565, 0x546));
            break;
        case 0x2C:
            gIconTable[slot] = Resource_Load(RES(0x56E, 0x54F));
            gIconTable[slot + 1] = Resource_Load(RES(0x56D, 0x54E));
            break;
        case 0x2D:
            gIconTable[slot] = Resource_Load(RES(0x56B, 0x54C));
            gIconTable[slot + 1] = Resource_Load(RES(0x56A, 0x54B));
            break;
        case 0x12:
            gIconTable[slot] = Resource_Load(RES(0x54B, 0x52C));
            gIconTable[slot + 1] = Resource_Load(RES(0x54A, 0x52B));
            break;
        case 0x1:
        case 0x2:
        case 0x3:
        case 0xC:
        case 0xD:
        case 0xE:
        case 0xF:
        case 0x10:
        case 0x11:
        case 0x1D:
        case 0x3B:
        case 0x3C:
        case 0x3D:
        case 0x3E:
            gIconTable[slot] = Resource_Load(RES(0x51D, 0x4FF));
            gIconTable[slot + 1] = Resource_Load(RES(0x51C, 0x4FE));
            break;
    }
    if (opaque) {
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[slot + 1]));
    }
}
