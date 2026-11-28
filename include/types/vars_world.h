#ifndef TYPES_VARS_WORLD_H
#define TYPES_VARS_WORLD_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as level, script, menu and HUD
 * objects. Offsets in the comments and pad names are Object offsets. Pointers to other types are
 * written `struct X *`. */

#include "ultra64.h"
#include "macros.h"
#include "types/vars_actor.h"

struct Object;
struct PauseMenu;

/* Sky and cloud layer (type 0x49, Level_SetupEnvironment; drawn by Sky_Draw). */
typedef struct SkyVars {
    /* 0x02C */ u8 pad_2C[0x38];
    /* 0x064 */ s32 tintR; /* tint the sky passes to its tintTarget each frame */
    /* 0x068 */ s32 tintG;
    /* 0x06C */ s32 tintB;
    /* 0x070 */ u8 pad_70[0x1C];
    /* 0x08C */ s32 spin; /* yaw spin per frame (plus random 0..spin); 0 = fixed */
    /* 0x090 */ s32 lightMode; /* scene light effect: 0 restore, 1 dim, 2 flicker, 3 lightning; clouds 4 = plain draw */
    /* 0x094 */ s32 tinted; /* draw with tintR..tintB (set by the sky each frame) */
    /* 0x098 */ struct Object *tintTarget; /* cloud layer that receives the sky's tint (olympus, braxlair) */
    /* 0x09C */ u8 pad_9C[0x4];
} SkyVars;
SIZE_ASSERT(SkyVars, 0x74);

/* astrlair fire lift and death floor (gAstrFire, gAstrDeath; AstrFire_Update). */
typedef struct AstrLiftVars {
    /* 0x02C */ u8 pad_2C[0x50];
    /* 0x07C */ s32 baseY; /* rest y; the lift rises to baseY + 200 */
    /* 0x080 */ u8 pad_80[0x8];
    /* 0x088 */ s32 riseTimer; /* frames left raised (600 on a gong hit, ScriptObj_Contact) */
    /* 0x08C */ u8 pad_8C[0x14];
} AstrLiftVars;
SIZE_ASSERT(AstrLiftVars, 0x74);

/* gryplair lava sliders gGrypLava1..4 (GrypSlider_Update, started by a broken statue). */
typedef struct GrypSliderVars {
    /* 0x02C */ u8 pad_2C[0x38];
    /* 0x064 */ s32 startX; /* start x; slides until 1000 from it */
    /* 0x068 */ s32 startZ; /* start z */
    /* 0x06C */ u8 pad_6C[0x8];
    /* 0x074 */ struct Object *hurt; /* hurt object (gGrypHurt1..4) moved along with it */
    /* 0x078 */ u8 pad_78[0x28];
} GrypSliderVars;
SIZE_ASSERT(GrypSliderVars, 0x74);

/* gryplair rising lava, death floor (GrypRiser_Update) and platform (GrypPlatform_Update). */
typedef struct GrypRiserVars {
    /* 0x02C */ u8 pad_2C[0x28];
    /* 0x054 */ s32 riseLeft; /* height to rise: +600 per slider started; risers rise 3 per frame, the platform acts at 2400 */
    /* 0x058 */ u8 pad_58[0x4];
    /* 0x05C */ s32 state; /* platform: 0 sinking, 1 waiting, 2 rising */
    /* 0x060 */ s32 counter; /* platform: distance moved (by 5 to 600) or frames left to wait (130) */
    /* 0x064 */ u8 pad_64[0x3C];
} GrypRiserVars;
SIZE_ASSERT(GrypRiserVars, 0x74);

/* Mill wheels and the traycus wheel (gMill1, gMill2, gTraycusWheel; Mill_Update). */
typedef struct MillVars {
    /* 0x02C */ u8 pad_2C[0x8];
    /* 0x034 */ s32 spinMode; /* rotZ spin: 0 -0x100, 1 -0x280, 2 +0x280 per frame */
    /* 0x038 */ u8 pad_38[0x68];
} MillVars;
SIZE_ASSERT(MillVars, 0x74);

/* Forest gates, left half (gForestDoor1L/2L; ForestGate_Update). */
typedef struct ForestGateVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ struct Object *otherHalf; /* right half, swung with it */
    /* 0x034 */ struct Object *openLeft; /* open-gate models shown once open */
    /* 0x038 */ struct Object *openRight;
    /* 0x03C */ s32 openVar; /* gDialogVars word that opens the gate */
    /* 0x040 */ s32 doneVar; /* gDialogVars word set when open; -1 none */
    /* 0x044 */ s32 waitFrames; /* frames before doneVar is set */
    /* 0x048 */ u8 pad_48[0x24];
    /* 0x06C */ s32 step; /* 0 wait, 1 swing, 2 finish */
    /* 0x070 */ s32 closedRotY; /* heading when closed (open = closed +/- 0x4000) */
    /* 0x074 */ s32 swingDir; /* nonzero: swings by +0x200 per frame, else -0x200 */
    /* 0x078 */ u8 pad_78[0x28];
} ForestGateVars;
SIZE_ASSERT(ForestGateVars, 0x74);

/* Chasm object gChasmTiltObject (trigger callback Chasm_TriggerUpdate). */
typedef struct ChasmVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ struct Object *link; /* object swapped in when the sequence ends (gChasmEndObject) */
    /* 0x034 */ u8 pad_34[0x34];
    /* 0x068 */ s32 tiltSpeed; /* rotX speed, +40 per frame */
    /* 0x06C */ s32 doneFrame; /* gFrameCount when it finished */
    /* 0x070 */ u8 pad_70[0x30];
} ChasmVars;
SIZE_ASSERT(ChasmVars, 0x74);

/* Gos pedestals and olympus pedestals and statues (GosPedestal_Update, OlympusPedestal_Update, OlympusKey_Update). */
typedef struct ShrineVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 index; /* MOJO p1: named-object slot id, picks the model slot and the gem bit */
    /* 0x034 */ u8 pad_34[0x20];
    /* 0x054 */ s32 state; /* 0/1/2/10 */
    /* 0x058 */ struct Object *model; /* spinning gem model (type 0x45) */
    /* 0x05C */ struct Object *glow; /* glow object (GlowDisc_Create) */
    /* 0x060 */ s32 baseY; /* y when raising/sinking starts */
    /* 0x064 */ s32 effectCount; /* objects spawned into gSpellEffects */
    /* 0x068 */ u8 pad_68[0x4];
    /* 0x06C */ s32 done; /* 1 once raised or sunk; read by the watching warp */
    /* 0x070 */ u8 pad_70[0x30];
} ShrineVars;
SIZE_ASSERT(ShrineVars, 0x74);

/* Olympus lift platform gOlympusWarp1, raised by OlympusKeyWarp_Update. */
typedef struct OlympusLiftVars {
    /* 0x02C */ u8 pad_2C[0x34];
    /* 0x060 */ s32 baseY; /* y before rising (rises to baseY + 700) */
    /* 0x064 */ u8 pad_64[0x3C];
} OlympusLiftVars;
SIZE_ASSERT(OlympusLiftVars, 0x74);

/* Warps (type 0x4C, MOJO kind 0x53; Warp_Update) and the scripted warps that end in it
 * (GosWarp_Update, OlympusKeyWarp_Update, OlympusBraxWarp_Update, OlympusPedWarp_Update, OlympusBlockWarp_Update). */
typedef struct WarpVars {
    /* 0x02C */ s32 area; /* MOJO p0: area it leads to */
    /* 0x030 */ s32 warpInId; /* MOJO p1: warp-in point (and GENOBJ camera) to arrive at */
    /* 0x034 */ s32 fadePlayer; /* MOJO p2: 1 = the player fades out first */
    /* 0x038 */ u8 pad_38[0x18];
    /* 0x050 */ s32 scriptId; /* MOJO p9: named-warp id 0x5C..0x63 */
    /* 0x054 */ s32 range; /* MOJO p10: player distance that starts it */
    /* 0x058 */ s32 fxStarted; /* script: sound and effects started */
    /* 0x05C */ struct Object *watched; /* script: shrine, pedestal or lift platform it waits for */
    /* 0x060 */ struct Object *statue; /* script: statue that takes the pedestal's model (OlympusPedWarp_Update) */
    /* 0x064 */ u8 pad_64[0x18];
    /* 0x07C */ s32 state; /* 0 wait, 1 fade start, 2 wait for the fade, 3 arrive */
    /* 0x080 */ u8 pad_80[0x4];
    /* 0x084 */ s32 unk_84; /* 5 in the MOJO template (Mojo_SetProperty), never read */
    /* 0x088 */ u8 pad_88[0x4];
    /* 0x08C */ struct Object *effects[4]; /* script: effect objects 0x73..0x76 (WarpFx_CreateLayer) */
    /* 0x09C */ u8 pad_9C[0x4];
} WarpVars;
SIZE_ASSERT(WarpVars, 0x74);

/* Warp-in points (type 0x4B, MOJO kind 0x54, gWarpInPoints). */
typedef struct WarpInPointVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 id; /* MOJO p1: id a warp's warpInId selects */
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 path; /* MOJO p3: path the player walks on arrival, + 1 (0 none) */
    /* 0x03C */ u8 pad_3C[0x64];
} WarpInPointVars;
SIZE_ASSERT(WarpInPointVars, 0x74);

/* The dinar effect (gDinarEffect, DinarEffect_Create; type 0xB): a sprite animated by Sprite_Animate
 * that plays a coin sound per animation loop while coins are left to drop (dinars taken or stolen). */
typedef struct DinarVars {
    /* 0x02C */ u8 pad_2C[0x10];
    /* 0x03C */ s32 frame; /* SpriteVars.frame; 0x17 = idle */
    /* 0x040 */ s32 firstFrame;
    /* 0x044 */ s32 lastFrame;
    /* 0x048 */ s32 oneShot;
    /* 0x04C */ s32 frameTicks;
    /* 0x050 */ u8 pad_50[0x2C];
    /* 0x07C */ s32 coinsLeft; /* coin sounds left to play (+5 per pickup or theft) */
    /* 0x080 */ s32 sfx; /* coin sound: 0x5B dinars picked up, 0x85 stolen by a thief */
    /* 0x084 */ u8 pad_84[0x1C];
} DinarVars;
SIZE_ASSERT(DinarVars, 0x74);

/* Chest (type 0x39, MOJO kinds 0x4F/0x52 CHEST; Chest_Update, Chest_Contact). */
typedef struct ChestVars {
    /* 0x02C */ u8 pad_2C[0x1C];
    /* 0x048 */ s32 number; /* MOJO p7: chest 0..15: dialog gChestDialogNames[number]; gDialogVars.chestOpen / chestClose */
    /* 0x04C */ u8 pad_4C[0x8];
    /* 0x054 */ s32 range; /* MOJO p10: its dialog trigger has range + 100 (ActorVars.range) */
    /* 0x058 */ u8 pad_58[0x48];
} ChestVars;
SIZE_ASSERT(ChestVars, 0x74);

/* Front-end controller (FrontEnd_Update, FrontEnd_Draw). */
typedef struct FrontEndVars {
    /* 0x02C */ s32 state; /* 0/2/3/4/999 */
    /* 0x030 */ struct Object *logo; /* FrontEnd_LogoUpdate object */
    /* 0x034 */ struct Object *pressStart; /* FrontEnd_PressStartUpdate object */
    /* 0x038 */ struct Object *menu; /* FrontEnd_MenuUpdate object */
    /* 0x03C */ struct Object *languageMenu; /* FrontEnd_LanguageMenuUpdate object */
    /* 0x040 */ u8 pad_40[0x28];
    /* 0x068 */ s32 unk_68; /* 6 at creation, never read */
    /* 0x06C */ s32 screens; /* drawn: bit 0 panorama, bit 1 main menu, bit 2 language menu */
    /* 0x070 */ u8 pad_70[0xC];
    /* 0x07C */ s32 promptTime; /* phase of the pulsing prompt (ticks) */
    /* 0x080 */ u8 pad_80[0x20];
} FrontEndVars;
SIZE_ASSERT(FrontEndVars, 0x74);

/* Front-end logo model (FrontEnd_LogoUpdate). */
typedef struct FrontEndLogoVars {
    /* 0x02C */ s32 state; /* 0/100/1/2/999 */
    /* 0x030 */ struct Object *controller; /* front-end controller */
    /* 0x034 */ s32 startFrame; /* gFrameCount at creation (waits 31 frames) */
    /* 0x038 */ u8 pad_38[0x68];
} FrontEndLogoVars;
SIZE_ASSERT(FrontEndLogoVars, 0x74);

/* Front-end press-start picture (FrontEnd_PressStartUpdate). */
typedef struct PressStartVars {
    /* 0x02C */ s32 state; /* 0/1/2/3/999 */
    /* 0x030 */ struct Object *controller; /* front-end controller */
    /* 0x034 */ s32 fade; /* picture alpha 0..255 */
    /* 0x038 */ u8 pad_38[0x1C];
    /* 0x054 */ s32 idleStart; /* frame the idle wait started (demo after 1571 frames) */
    /* 0x058 */ u8 pad_58[0x48];
} PressStartVars;
SIZE_ASSERT(PressStartVars, 0x74);

/* Front-end main menu and language menu (FrontEnd_MenuUpdate, FrontEnd_LanguageMenuUpdate). */
typedef struct FrontEndMenuVars {
    /* 0x02C */ s32 state; /* 0 fade in, 100 load, 1 input, ...; 999 idle; main menu 4/8: confirm box shown */
    /* 0x030 */ struct Object *controller; /* front-end controller */
    /* 0x034 */ s32 fade; /* screen alpha 0..255 (255 = shown) */
    /* 0x038 */ u8 pad_38[0x1C];
    /* 0x054 */ s32 sel; /* selected entry: main menu 0-2 save slots, 3 effects, 4 music; language */
    /* 0x058 */ s32 dx; /* main menu: pending left/right input (-1/0/1) */
    /* 0x05C */ s32 dy; /* pending up/down input (-1/0/1) */
    /* 0x060 */ s32 sfxLevel; /* main menu: effects volume dots 0..22 */
    /* 0x064 */ s32 musicLevel; /* main menu: music volume dots 0..22 */
    /* 0x068 */ s32 delay; /* frames between fade steps (6) */
    /* 0x06C */ u8 pad_6C[0x34];
} FrontEndMenuVars;
SIZE_ASSERT(FrontEndMenuVars, 0x74);

/* Story picture show (gStoryPictureObj; StoryPicture_Update, StoryPicture_Draw). */
typedef struct StoryPictureVars {
    /* 0x02C */ s32 state; /* 0/200/100/1/2/10/11/12 */
    /* 0x030 */ s32 story; /* story sequence (gStoryDialogs index) */
    /* 0x034 */ s32 nextPicture; /* number of the picture fading in */
    /* 0x038 */ s32 nextPictureRsc; /* its resource */
    /* 0x03C */ s32 picture; /* number of the shown picture (< 41: framed) */
    /* 0x040 */ s32 pictureRsc; /* its resource */
    /* 0x044 */ s32 crossFade; /* cross-fade alpha 0..255 */
    /* 0x048 */ s32 frameRsc; /* frame picture resource */
    /* 0x04C */ s32 frameTlutRsc; /* TLUT resource of the framed pictures */
    /* 0x050 */ s32 fullTlutRsc; /* TLUT resource of the full-screen pictures */
    /* 0x054 */ s32 fadeStep; /* alpha step per frame of the cross-fade and narrator */
    /* 0x058 */ struct Object *narrator; /* narrator actor (actor_spawn type 10) */
    /* 0x05C */ s32 narratorFading; /* narrator still fading in */
    /* 0x060 */ u8 pad_60[0x40];
} StoryPictureVars;
SIZE_ASSERT(StoryPictureVars, 0x74);

/* Area switch objects (gSwitchObjects, MOJO kind 0x42; SwitchObj_RemovePressed). */
typedef struct SwitchVars {
    /* 0x02C */ s32 pressedModel; /* MOJO p0: model left in its place: 0 slot 0x66, 1 slot 0x67 */
    /* 0x030 */ s32 varMask; /* MOJO p1: bits of the area's gDialogVars word that remove it */
    /* 0x034 */ u8 pad_34[0x6C];
} SwitchVars;
SIZE_ASSERT(SwitchVars, 0x74);

/* Enemy health bar (gEnemyHealthBar, EnemyHealthBar_Create; drawn by Hud_Update). */
typedef struct EnemyHealthBarVars {
    /* 0x02C */ u8 pad_2C[0x28];
    /* 0x054 */ s32 unk_54; /* 0 at creation, never read */
    /* 0x058 */ struct Object *target; /* enemy shown (cleared when the bar times out) */
    /* 0x05C */ s32 health; /* enemy health shown */
    /* 0x060 */ s32 maxHealth;
    /* 0x064 */ s32 timer; /* frames the bar stays */
    /* 0x068 */ u8 pad_68[0x38];
} EnemyHealthBarVars;
SIZE_ASSERT(EnemyHealthBarVars, 0x74);

/* Area exits (model 0x4D, MOJO chunk 0x52; AreaExit_Update). */
typedef struct AreaExitVars {
    /* 0x02C */ u8 pad_2C[0xC];
    /* 0x038 */ s32 area; /* area entered */
    /* 0x03C */ u8 pad_3C[0x64];
} AreaExitVars;
SIZE_ASSERT(AreaExitVars, 0x74);

/* Lock-on and candidate markers (TargetMarker_Create, CandidateMarker_Create; TargetMarker_Update). */
typedef struct TargetMarkerVars {
    /* 0x02C */ u8 pad_2C[0x28];
    /* 0x054 */ struct Object *target; /* object marked */
    /* 0x058 */ u8 pad_58[0x48];
} TargetMarkerVars;
SIZE_ASSERT(TargetMarkerVars, 0x74);

/* Falling blocks (MOJO kind 0x56; FallingBlock_Update). */
typedef struct FallingBlockVars {
    /* 0x02C */ s32 shake; /* screen shake strength */
    /* 0x030 */ s32 moveFrames; /* frames left moving */
    /* 0x034 */ s32 step; /* y step per frame */
    /* 0x038 */ u8 pad_38[0x4];
    /* 0x03C */ s32 delay; /* frames before it moves */
    /* 0x040 */ s32 breakHealth; /* health as a breakable (type 0x40) once down; <= 0 none */
    /* 0x044 */ u8 pad_44[0x10];
    /* 0x054 */ s32 range; /* player distance that starts it; <= 0 at once */
    /* 0x058 */ u8 pad_58[0x34];
    /* 0x08C */ s32 countdown; /* 0 idle; delay + 1 counting down to 2; 2 while moving */
    /* 0x090 */ u8 pad_90[0x10];
} FallingBlockVars;
SIZE_ASSERT(FallingBlockVars, 0x74);

/* Model 0x38 that breaks when the player comes near (CollapsingHut_Create, CollapsingHut_Update). */
typedef struct BreakOnApproachVars {
    /* 0x02C */ u8 pad_2C[0x28];
    /* 0x054 */ s32 range; /* player distance that starts it */
    /* 0x058 */ u8 pad_58[0x30];
    /* 0x088 */ struct Object *piece; /* broken piece (model slot 0x39) shown at the end */
    /* 0x08C */ s32 started; /* animation started */
    /* 0x090 */ u8 pad_90[0x10];
} BreakOnApproachVars;
SIZE_ASSERT(BreakOnApproachVars, 0x74);

/* Any object fading out (Obj_StartFadeOut, Obj_FadeOutUpdate). */
typedef struct FadeVars {
    /* 0x02C */ u8 pad_2C[0x5C];
    /* 0x088 */ s32 fadeStep; /* alpha step per frame */
    /* 0x08C */ s32 fadeDelay; /* frames before the fade; 1 = fading */
    /* 0x090 */ u8 pad_90[0x10];
} FadeVars;
SIZE_ASSERT(FadeVars, 0x74);

/* Item shown on pickup (PickupItem_Create, PickupItem_Update). */
typedef struct PickupItemVars {
    /* 0x02C */ u8 pad_2C[0x60];
    /* 0x08C */ s32 showTimer; /* frames before it fades (240) */
    /* 0x090 */ u8 pad_90[0x10];
} PickupItemVars;
SIZE_ASSERT(PickupItemVars, 0x74);

/* Breaking animation of a breakable (type 0xB, Breakables_LoadModels; BreakAnim_Update). */
typedef struct BreakAnimVars {
    /* 0x02C */ struct Object *host; /* object it plays on, destroyed at the end; NULL none */
    /* 0x030 */ u8 pad_30[0x70];
} BreakAnimVars;
SIZE_ASSERT(BreakAnimVars, 0x74);

/* Moving traps: blades, slabs, spikes (MOJO kind 0x50; MovingTrap_Update). */
typedef struct MovingTrapVars {
    /* 0x02C */ s32 axis; /* MOJO p0: axis: 0 x, 1 y, 2 z */
    /* 0x030 */ s32 damage; /* MOJO p1: crush damage; 0 = does not crush */
    /* 0x034 */ s32 distance; /* MOJO p2: travel distance */
    /* 0x038 */ s32 waitFar; /* MOJO p3: wait at the far end (1/15 s, ticks after state 0) */
    /* 0x03C */ s32 waitStart; /* MOJO p4: wait at the start (1/15 s, ticks after state 0) */
    /* 0x040 */ s32 speedOut; /* MOJO p5: speed outwards (x10 per 100 ticks, signed) */
    /* 0x044 */ s32 speedBack; /* MOJO p6: speed back (signed) */
    /* 0x048 */ s32 carrySides; /* MOJO p7: carries the player: 0 both ways, 1 out only, 2 back only */
    /* 0x04C */ s32 crushSides; /* MOJO p8: crushing sides (0, 1..3, -2, -3) */
    /* 0x050 */ s32 startDelay; /* MOJO p9: delay before the first move (1/15 s, then ticks left) */
    /* 0x054 */ u8 pad_54[0x1C];
    /* 0x070 */ s32 moved; /* distance moved in the current leg */
    /* 0x074 */ s32 startX;
    /* 0x078 */ s32 startY;
    /* 0x07C */ s32 startZ;
    /* 0x080 */ s32 sector; /* ActorVars.sector; moves only in the player's sector or at -1 */
    /* 0x084 */ s32 state; /* 0 init, 1 start delay, 2 wait, 3 out, 4 wait, 5 back */
    /* 0x088 */ s32 waitTicks; /* ticks waited at an end */
    /* 0x08C */ u8 pad_8C[0x14];
} MovingTrapVars;
SIZE_ASSERT(MovingTrapVars, 0x74);

/* mnemlair targets (MOJO kind 0x4A; MnemTarget_Update). */
typedef struct MnemTargetVars {
    /* 0x02C */ s32 number; /* MOJO p0: target number 1..8 (aim order) */
    /* 0x030 */ s32 state; /* 0 standing, 1 falling */
    /* 0x034 */ s32 spinX; /* rotX spin per frame while falling */
    /* 0x038 */ s32 spinY; /* rotY spin per frame while falling */
    /* 0x03C */ u8 pad_3C[0x40];
    /* 0x07C */ s32 lastHealth; /* health last frame */
    /* 0x080 */ u8 pad_80[0x20];
} MnemTargetVars;
SIZE_ASSERT(MnemTargetVars, 0x74);

/* mnemlair spouts (MOJO kind 0x49; MnemSpout_Update). */
typedef struct MnemSpoutVars {
    /* 0x02C */ s32 number; /* MOJO p0: spout number 1..4 */
    /* 0x030 */ s32 state; /* 0 idle, 1 fire, 2 wait */
    /* 0x034 */ struct Object *shot; /* particle generator fired at the boss */
    /* 0x038 */ u8 pad_38[0x68];
} MnemSpoutVars;
SIZE_ASSERT(MnemSpoutVars, 0x74);

/* mnemlair doors (MOJO kind 0x48; MnemDoor_Update). */
typedef struct MnemDoorVars {
    /* 0x02C */ s32 number; /* MOJO p0: door number 1..4 (slide direction; door 1 owns the effect) */
    /* 0x030 */ s32 state; /* 0..4 */
    /* 0x034 */ s32 counter; /* state 1: frame stamp; state 2: distance slid (to 2300) */
    /* 0x038 */ struct Object *effect; /* door 1: particle generator */
    /* 0x03C */ u8 pad_3C[0x64];
} MnemDoorVars;
SIZE_ASSERT(MnemDoorVars, 0x74);

/* mnemlair water columns (MOJO kind 0x47; MnemWater_Update). */
typedef struct MnemWaterVars {
    /* 0x02C */ s32 number; /* MOJO p0: column number 1..14 */
    /* 0x030 */ s32 growing; /* 1 while growing */
    /* 0x034 */ s32 fullFrames; /* frames at full size (done after 25) */
    /* 0x038 */ u8 pad_38[0x68];
} MnemWaterVars;
SIZE_ASSERT(MnemWaterVars, 0x74);

/* Pause screen object (Game_Start; Pause_Update and the pause draws). */
typedef struct PauseVars {
    /* 0x02C */ u8 pad_2C[0x1C];
    /* 0x048 */ s32 menuSel; /* selected entry of the debug menu */
    /* 0x04C */ u8 pad_4C[0x2C];
    /* 0x078 */ s32 invSel; /* selected inventory slot 0..11; -1 none */
    /* 0x07C */ s32 next; /* screen to switch to once faded out (NEXT_*) */
    /* 0x080 */ u8 pad_80[0x4];
    /* 0x084 */ struct PauseMenu *menu; /* debug menu shown */
    /* 0x088 */ u8 pad_88[0x8];
    /* 0x090 */ s32 invCount; /* inventory items owned */
    /* 0x094 */ s32 invRow; /* first inventory row shown */
    /* 0x098 */ u8 pad_98[0x8];
} PauseVars;
SIZE_ASSERT(PauseVars, 0x74);

/* Dialog runner (gDialogObj, Dialog_CreateObject; DisplayDialog). */
typedef struct DialogObjVars {
    /* 0x02C */ s32 state; /* 0 idle, 1 run, 2 close */
    /* 0x030 */ s32 current; /* index of the current dialog in the file; -1 none */
    /* 0x034 */ struct Object *savedCamTarget; /* camera target restored after the dialog; NULL none */
    /* 0x038 */ s32 restoreCamMode; /* camera mode set after the dialog; 0 none */
    /* 0x03C */ u8 pad_3C[0x40];
    /* 0x07C */ s32 closedFrame; /* gFrameCount when the last dialog closed */
    /* 0x080 */ u8 pad_80[0x20];
} DialogObjVars;
SIZE_ASSERT(DialogObjVars, 0x74);

/* Save menu (SaveMenu_Create): a state machine over the table at `states`. */
typedef struct SaveMenuVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 state; /* index of the current state */
    /* 0x034 */ void (**states)(struct Object *); /* state table (sSaveMenuStates) */
    /* 0x038 */ s32 cursor; /* selected menu item */
    /* 0x03C */ s32 entered; /* set on entering a state */
    /* 0x040 */ u8 pad_40[0xC];
    /* 0x04C */ s32 cursorTime; /* gTimeTicks of the last cursor move */
    /* 0x050 */ s32 unk_50; /* 0 when the menu ends, never read */
    /* 0x054 */ s32 unk_54; /* 5000 when the title or developer screen ends, never read */
    /* 0x058 */ u8 pad_58[0x24];
    /* 0x07C */ s32 unk_7C; /* 0 at creation, never read */
    /* 0x080 */ u8 pad_80[0x20];
} SaveMenuVars;
SIZE_ASSERT(SaveMenuVars, 0x74);


#endif
