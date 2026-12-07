# src/game/world/game — decompilation notes

## Summary

A large game TU (68 functions, us `A450-11C70`) that ties the game together: game start and area
changes, the HUD, object helpers used by every actor, player switching and lock-on, and the
per-frame functions of several level objects (warps, chests, moving traps, area exits, the
Mnemosyne arena). All 68 functions are written in C: **65 match in every version**, 3 are
`NON_MATCHING` (readable C kept under `#ifdef NON_MATCHING`).

Evidence for the parts:
- Game start / area change: `Game_Start` (called from `save`) frees the menu resources
  (`gMenuResIds`), creates the pause object (`Pause_Update`) and the HUD, loads the shared
  resources (`Game_LoadSharedResources`) and enters area 0x2C as player type 1; `Area_Enter` enters an
  area: `Mojo_LoadLevel(gLevelTable[area].mojoId, .texBankId, 0)`, `Level_SetupEnvironment`,
  `Level_InitScripts`, creates the player of type `gPlayerType` (string `"Unknown player
  type:%d\n"`), and `malloc`s the pause-screen buffer `gPauseHeapReserve` (0x1D9C0, PAL 0x208B0, the
  size `Pause_Close` uses). `Area_Leave` / `Area_ResetState` free and reset the per-area state.
  `Area_MakeDialogNames` builds the area's dialog names (`"DLROOM_%d_%d"`, `"DLV%s_%d"`,
  `"DLCHEST_%s_%d"`; the chest names are the `Trigger_Add` names of mojo kind 0x4F/0x52).
- HUD: `Hud_Update` (update of the object made by `Hud_Create`) draws the health bars
  (`Hud_DrawHealthBar`), the current item (`Item_LoadIcon`), elemental item counts, Serena's gauges
  (`Hud_DrawAimGauge`) and aim reticle, the charge gauge (`Hud_DrawLiftGauge`), the dinar count
  (`gItems[1][0]`), the on-screen message (`gMessageText`) and a trigger timer (`"Time Left: "`).
- Level objects: the mojo object kinds set these per-frame functions (research/decomp/mojo.md):
  0x47 `MNGWATR1-6` `MnemWater_Update`, 0x48 `MNDOOR1-4` `MnemDoor_Update`, 0x49 `MNSPOUT1-4`
  `MnemSpout_Update`, 0x4A `MNTARGT1-6` `MnemTarget_Update`, 0x4F/0x52 `)CHEST` `Chest_Update`, 0x50
  `LBBLADE`/`LBSLAB`/`LBSPIK` `MovingTrap_Update`, 0x52 area exit `AreaExit_Update`, 0x53 `WARP`/`CUBE`
  `Warp_Update`, 0x56 `FallingBlock_Update`; actor 0x16 is `CollapsingHut_Create`.
- Player helpers used by the three player TUs (`tu_6BA50` types 1-2, `tu_66C50` types 3-4,
  `serena` type 5): `Player_Switch` switches the controlled character (fatal errors `"Unknown
  player idx free:%d\n"`, `"Unknown player idx set:%d\n"`), `Player_GiveControl` / `Player_TakeControl`
  give / take control, `Player_ChooseAttack` picks the attack, `Player_Slide` slides down slopes,
  `GameOver_Update` is the game over, `Obj_SavePos` .. `Obj_RestorePosKeepRot` save and restore the
  position (used by 20 TUs).

### TU boundaries

No `__FILE__` string and no padding inside the range. `research/tu/game_text.tsv` allows a cut
only where a function starts 16-aligned in every version with no padding: before
`Hud_DrawHealthBar` and before `Hud_Update` (both "ro ok"); every other start is unaligned in some
version. Neither is confirmed: no section evidence separates them (the first part has no
`.data`; its only unreferenced `.rodata`, `sGameFilePadMsg` `"_gamefile_ size:%d  Must add (%d) bytes
to pad[]\n"`, a compiled-out save-size check, lies after `Area_Enter`'s jump tables and before
`Hud_DrawLiftGauge`'s colours). Functionally the parts would be game/area setup
(`DelayLoop`..`Game_FreeSharedResources`), the bar drawers (`Hud_DrawHealthBar`..`Hud_DrawAimGauge`) and the
rest (HUD onward). The TU ends with 2 `nop`s of padding in us (none in PAL), a normal object end.
Recommendation: keep one TU.

## Functions (ROM order)

Callers: inside the TU / other TUs (from the us asm).

| function | what it does | callers in TU | callers elsewhere | status |
|---|---|---|---|---|
| `DelayLoop` | Busy-waits by computing 100000 integer square roots. | Player_Switch PickupItem_Destroy Area_Leave GameOver_Update | level pause serena tu_66C50 tu_6BA50 | matching |
| `DinarEffect_Update` | Per-frame function of the dinar effect: while unk_7C coins are left to drop, plays sound unk_80 each time Sprite_Animate moves it out of state 0x17. | DinarEffect_Create | - | matching |
| `DinarEffect_Create` | Creates the dinar effect object gDinarEffect. | Game_LoadSharedResources | - | matching |
| `Game_LoadSharedResources` | Loads the resources kept for the whole game: shared models and images, the HUD pictures, and creates the dinar effect. | Game_Start | - | matching |
| `Area_SelectPlayerType` | Sets gPlayerType and gDialogVars.playerType for an area: playerType -1 gives the area's default; otherwise areas 8, 9, 0x15 and 0x2A turn type 1/3 into 2/4, the others turn 2/4 into 1/3. Each case stores both globals; jump2 merges the stores behind a label it creates, so the cases keep their own `li $v0, K; j end` blocks. | AreaExit_Update Warp_Update | main pause | matching |
| `Area_Enter` | Enters an area: keeps the current player's health by player type, frees the menu resources, creates the player of type gPlayerType, loads the level and its scripts, and with `atStart` puts the player on the start camera's path. | Game_Start AreaExit_Update Warp_Update GameOver_Update | level main pause | matching |
| `Game_Start` | Starts a new game: frees the menu resources, creates the pause object, loads the shared resources, resets items and collision state, and enters area 0x2C as player type 1. | - | save | matching |
| `Game_FreeSharedResources` | Destroys every object of type 0 and frees the resources of tag 0. | - | - | matching |
| `Hud_DrawHealthBar` | Draws a horizontal bar filled to `fraction` inside its frame image: the small red bar (frame gIconTable[1]) with `small`, else the green one (frame gIconTable[0]). | Hud_Update | pause | matching |
| `EnemyHealthBar_Create` | Creates the enemy health bar object gEnemyHealthBar. | - | level | matching |
| `Hud_DrawLiftGauge` | Draws a vertical bar filled to `fraction` inside the frame gIconTable[2]: green while the player charges (animation 0x15E/0x15F with unk_50 == 1), else blue; orange behind it in animation 0x15D. | Hud_Update | - | matching |
| `Hud_DrawAimGauge` | Draws two vertical bars in the frame gIconTable[2]: `back` in red behind `front` in green. | Hud_Update | - | matching |
| `Hud_Update` | HUD (update function of the object made by Hud_Create): player health bar, enemy health bar, current item, elemental items, charge or aim gauges, dinar count, on-screen message and the timer of trigger gTrigChironPoint8. In the hub areas only the health bar; once gGameOver is set it fades to black and shows the picture in SLOT_GAME_OVER. | Hud_Create | - | matching |
| `Hud_Create` | Creates the HUD object (update Hud_Update). | Game_Start | - | matching |
| `Obj_SavePos` | Saves the position and unk_4..unk_C (restored by Obj_RestorePos). | Player_Slide | ares braxis camera cyclops harpy minotaur mnem model npc serena thief tu_304C0 tu_54760 tu_56610 tu_63160 tu_66C50 tu_6BA50 tu_7A8B0 witch | matching |
| `Obj_RestorePos` | Restores the position and unk_4..unk_C saved by Obj_SavePos. | - | ares camera thief tu_304C0 tu_56610 tu_63160 | matching |
| `Obj_RestorePosKeepY` | Restores x, z and unk_4..unk_C saved by Obj_SavePos, keeping the height. | - | ares minotaur thief tu_304C0 tu_54760 | matching |
| `Obj_RestorePosKeepRot` | Restores the position saved by Obj_SavePos. | MovingTrap_Update | ares serena tu_304C0 tu_54760 witch | matching |
| `AreaExit_Draw` | Does nothing (update of a used area exit). | AreaExit_Update | - | matching |
| `AreaExit_Update` | Update of an area exit (mojo kind 0x52, model slot 0x4D; unk_38: area): within 700 of the player in every axis it stops updating; within 350 it enters the area. | - | mojo | matching |
| `TargetMarker_Update` | Per-frame function of the target marker (types 0x43/0x44): follows the object in unk_54 above its head, spinning, with the model showing whether it can be locked on; drops the target once it is dead, hidden or held, or the player is dead. | TargetMarker_Create CandidateMarker_Create | - | matching |
| `Weapon_Create` | Creates a static model object (type 0x42) of model slot `model` at scale 1. | - | ares | matching |
| `TrailEffect_Destroy` | Destroy function of a trail effect: frees its two buffers. | TrailEffect_Create | - | matching |
| `TrailEffect_Create` | Creates a trail effect (drawn by DrawTrailEffect) between the points `start` and `end` of the model matrix `mtxIndex`, `count` segments long (at most 16 points) in `color`. | - | ares minotaur tu_66C50 | matching |
| `TargetMarker_Create` | Creates the target marker of the player (type 0x44, model slot 0x4E) gTargetMarker. | - | level | matching |
| `CandidateMarker_Create` | Creates the second target marker (type 0x43, model slot 0x4F) gCandidateMarker. | - | level | matching |
| `func_8000BE98` | Creates an object of type 6. | - | tu_272F0 | matching |
| `Camera_Create` | Creates the camera object gCamera. | - | tu_272F0 | matching |
| `Player_Land` | Lands an object on the floor at `floorY`: stops its fall and, for a player that was falling (unk_48 > 0), runs the landing of its player type. | - | serena tu_66C50 tu_6BA50 | matching |
| `LiftGauge_Step` | Steps the gauge `value` (0..100000): mode 0 drains it by a growing amount (rate / 16 plus sGaugeDrainStep, which grows every 32 frames); mode 0x8000 refills it by 10000 - rate when the button A of controller `port` is pressed, else drains it every other frame. Returns the new value (undefined for other modes). | - | tu_6BA50 | matching |
| `LevelBounds_Reset` | Empties the level bounding box (gLevelBoundsMin min, gLevelBoundsMax max). | - | mojo | matching |
| `LevelBounds_AddModel` | Grows the level bounding box by model slot `slot` placed at (x, y, z); gLevelLowestY tracks the lowest point. | - | mojo | matching |
| `Player_Switch` | Switches the player character in two steps. State 1 (when `newType` differs from the player's): saves both characters' positions and headings, plays the swap animation on both and points the camera at the player; returns state 2. State 2: turns the player into an NPC at its saved place and the NPC `other` into the player of type `newType`, frees the old player's resources (tag 5/7/9) and restores the camera. The state is kept in gPlayerSwitchState. | - | dialog main | matching: the old/new player and type stores come first (`sSwitchOldType = player->vid;` before the gTriggers store), so the store to sSwitchNewType makes cse drop the compare's load of `vid` (any store invalidates varying-address memory in cse) and the ROM's second `lw` stays before the gTriggers store; sched moves the scalar stores down. The new player is one variable per case (herc/iolaus/serena) so that each stays block-local in $v0 and jump2 merges the gPlayer/health tails |
| `Player_DropLockOn` | Drops the player's lock-on: plays the type's lock animation while alive and clears the target (unk_54) and the marker gTargetMarker's target. | TargetMarker_Update | serena | matching |
| `Player_ChooseAttack` | Chooses the player's attack (unk_2C) against `target`: 2 when the target can be finished (unk_54 >= unk_B0) and is in reach; while locked on (unk_54) and moving (unk_44 > 20), 4 (5 within 10 frames of a back attack) toward the target or 3 away from it; else 1 when moving, 0 standing. Also keeps a 10-frame timer per stick quadrant (sStickQuadrantTimers) while moving. | - | serena tu_66C50 tu_6BA50 | matching: the type test is written negated, `if (!(IN_RANGE(type, 31, 36) || type == OBJ_TYPE_DUMMY)) inReach = TRUE; else inReach = Obj_InView(...)`, so `inReach = TRUE` is the fall-through of a `beq` and reorg takes it into the slot unannulled (the ROM's `bne`); with the arms the other way round it came from the branch target as a `bnel`. The late $s1 copy comes from `target = targetArg;` just before the lock-on test; inReach gets $a2 only with the do-while(0) around the lock-on `inReach = TRUE` |
| `Hud_LoadPictures` | Loads the HUD pictures into their gIconTable slots (allocation tag 3). | Game_LoadSharedResources GameOver_Update | pause | matching |
| `Breakables_LoadModels` | Loads the shared item models and creates one hidden model actor (type 0xB, 1/16 scale) for each, in gBreakableActors[0]..gBreakableActors[10]. | Game_LoadSharedResources | - | matching |
| `FallingBlock_Update` | Per-frame function set by mojo kind 0x56 (a falling block): once the player is within unk_54 (or at once when unk_54 <= 0) it shakes the screen and starts the rumble sound; after unk_3C frames it moves by unk_34 per frame for unk_30 frames while shaking; then it stops the sound and, with unk_40 > 0, becomes a breakable object (type 0x40) of that health. | - | mojo | matching |
| `CollapsingHut_Create` | Creates a model actor (type 0x48) of model slot `model` at (x, y, z). Model 0x38 also gets its breaking piece (model slot 0x39) and breaks when the player comes near (CollapsingHut_Update). | - | mojo | matching |
| `CollapsingHut_Update` | Per-frame function of model 0x38 (CollapsingHut_Create): when the player comes within unk_54 it plays its animation once with sound 0x39; at the end it is replaced by its piece (unk_88), which fades out (Obj_StartFadeOut). `done` is assigned in both branches, so cse2 keeps it for the piece's collision store instead of the register holding 1. | CollapsingHut_Create | - | matching |
| `Obj_FadeOutUpdate` | Fade-out (set by Obj_StartFadeOut): waits unk_8C frames, then lowers the alpha unk_18 by unk_88 per frame and destroys the object at 0. | Obj_StartFadeOut | - | matching |
| `Obj_StartFadeOut` | Makes an object fade out by `step` per frame after `delay` frames (Obj_FadeOutUpdate). | CollapsingHut_Update | tu_304C0 tu_6BA50 | matching |
| `PickupItem_Update` | Per-frame function of the item shown on pickup (PickupItem_Create): stays 250 units in front of the camera, spinning; after unk_8C frames (at once while gDialogActive is clear) it fades out and, for model slot 0x69, destroys itself. | PickupItem_Create | - | matching |
| `Item_ShowPickup` | Shows the model of `item` in front of the camera when it is picked up (PickupItem_Create); the item model is loaded into slot 0x69, some items use a fixed model slot. | - | dialog | matching |
| `PickupItem_Destroy` | Destroy function of the item shown on pickup: frees it and the model resources (tag 4). | PickupItem_Create | - | matching |
| `PickupItem_Create` | Creates the item shown on pickup (type 8) from model slot `slot`, in front of the camera. | Item_ShowPickup | - | matching |
| `Warp_Update` | Per-frame function of a warp (mojo kind 0x53, "WARP"/"CUBE"; unk_2C: area it leads to, unk_30: warp-in point id, unk_34 == 1: the player fades out first). State unk_7C: 0 waits for the player within unk_54; 1 starts the fade; 2 waits for it (fade state sWarpFadeState); 3 changes the area if needed, puts the player at the warp-in point sWarpInPointId with its path and camera. | - | level mojo | matching |
| `Player_GiveControl` | Gives the player back its normal per-frame function (unless it walks a path), outside demos and while alive. | Player_Switch Warp_Update Player_WarpTo | camera dialog level main npc | matching |
| `Player_TakeControl` | Takes control from the player: clears its unk_48 (kept at -1, and at -2 in area 0xC) and sets the idle per-frame function of its type. | Warp_Update | camera cyclops dialog level main npc | matching |
| `BreakAnim_Update` | Update of an object playing a one-shot animation on the object unk_2C (copying its position and rotation): at the end it fades out by 10 per frame, then destroys both. | - | tu_304C0 tu_6BA50 | matching |
| `Chest_Update` | Per-frame function of a chest (mojo kinds 0x4F/0x52, ")CHEST"): plays animation 7 or 8 once when gDialogVars.unk_74 / unk_78 name this chest (unk_48). | - | mojo | matching |
| `Area_MakeDialogNames` | Builds the dialog names of an area: gNpcDialogNames[i] "DLROOM_<room>_<i>" in the inside areas (rooms numbered from area 0x18), else "DLV<first 4 letters of the area name>_<i>", and gChestDialogNames[i] "DLCHEST_<area name>_<i>", for i 0..15. | Area_Enter | - | matching |
| `MovingTrap_Update` | Per-frame function of a moving trap (mojo kind 0x50: "LBBLADE", "LBSLAB", "LBSPIK") along axis unk_2C, unk_34 units from its start (unk_74..unk_7C) at speed unk_40 out and unk_44 back, waiting unk_3C / unk_38 ticks at the ends (state unk_84; first start after unk_50; unk_80 links it to the player's unk_80). It carries the player standing on it, pushes the player out of its box, and with unk_30 > 0 crushes the player on its leading side (unk_4C) for unk_30 damage. unk_190 is its sound emitter. | - | mojo | matching |
| `Area_Leave` | Leaves the current area: frees its resources and those of the players and effects. | Area_Enter | - | matching |
| `func_8000F208` | Moves the HUD (type 9) to the last update pass and stops the object of type 6. | Area_Enter | - | matching |
| `Area_ResetState` | Resets the per-area state before a level is loaded. | Area_Enter | - | matching |
| `MnemTarget_Update` | Per-frame function of a target in the Mnemosyne fight (mojo kind 0x4A, "MNTARGT1-6"; unk_2C: its number): when broken it advances gDialogVars.unk_94 (at steps 9, 12, 15 and 18 the boss is hurt) and falls with a random spin, bouncing on the floor at -900; it is the aim target gMnemAimTarget while the fight is at its step. | - | mojo | matching |
| `MnemTarget_FallenUpdate` | Per-frame function of a fallen target: hidden while the player is within 1000. | MnemTarget_Update | - | matching |
| `MnemSpout_Update` | Per-frame function of a spout in the Mnemosyne fight (mojo kind 0x49, "MNSPOUT1-4"; unk_2C: its number): fires at the boss when gDialogVars.unk_94 reaches 9, 12, 15 or 18 (spouts 1-4), then after 80 frames advances the fight and lets the boss resume. | - | mojo | matching |
| `MnemDoor_Update` | Per-frame function of a door of the Mnemosyne arena (mojo kind 0x48, "MNDOOR1-4"; unk_2C: 1-4, unk_190: its sound emitter): once gDialogVars.unk_94 reaches 3 it waits 30 frames, then (door 1 starting the effect in unk_38) slides outwards 2300 units, advancing the fight; once unk_94 reaches 20 it snaps back to its end position with sound 0x5C. | - | mojo | matching |
| `MnemWater_Update` | Per-frame function of a water column in the Mnemosyne fight (mojo kind 0x47, "MNGWATR1-6"; unk_2C: 1-14): at fight steps 8, 9, 11, 12, 14, 15 and 17 the next two columns start in turn (gDialogVars.unk_98 counts the started ones), each growing to 26880 in x scale over 26 frames with sound 0x15. | - | mojo | matching: each pair has its own sound call (else-if; jump2 merges all but step 8's, whose `growing = 1` store reuses the $s1 known to hold 1); the second switch sets maxScale/growStep in 13 separate cases and the default (separate bodies keep the jump table; jump2 merges them into the constant loads at its target) |
| `Obj_SubtractHealth` | Subtracts `damage` from the health unk_B4, down to 0. | - | serena tu_56610 | matching |
| `Player_Slide` | Per-frame function of a player sliding down a slope: until it reaches flat ground (sSlideOnFlat) the slope pushes it (gravity minus 1.1 times its component along the floor normal); then it plays its walk or run animation by stick strength until the stick leaves the quadrant it held when the slide started (sSlideStickQuadrant) or is released, and gets its normal per-frame function back. | - | serena tu_66C50 tu_6BA50 | matching |
| `Obj_HitPlayerInRange` | Hits `target` (a player) from `obj` when it is alive and within 450: 360 damage through Obj_TakeDamage, else the hit reaction of its player type; plays sound 0x1A on a hit at most every 5 frames (unk_DC). | - | mnem | matching |
| `GameOver_Update` | Game over (per-frame function of the dead player): stops rumble and sound, frees the HUD pictures and loads the game-over picture; the screen fades to black (Hud_Update) and after 120 frames the game restarts in area 0x2C. | - | serena tu_66C50 tu_6BA50 | matching |
| `func_80010AB8` | Does nothing. | - | - | matching |
| `Player_WarpTo` | Puts the player at warp-in point `id` (with its path) and selects the camera of that point; without one the camera follows the player. | - | main | matching |
| `Item_LoadIcon` | Loads the icon of `item` (an image and its TLUT) into gIconTable[slot] and [slot + 1] and makes the TLUT opaque; items without an icon of their own share one. | Hud_Update | pause | matching |

`Game_FreeSharedResources` and `func_80010AB8` have no callers.

## Data owned

Kept as generated pieces (`.data`, `.bss`, and the `.rodata` stubs of `NON_MATCHING` functions).
Identified while writing the C (types used in the `.c` / header):
- `gIconTable` slots: 0/1 bar frames, 2 vertical gauge frame, 3-12 elemental item icons
  (rows 59-62 of `gItems`), 13/14 current item, 15-22 HUD/aim images, 23-26 dinar images, 27 drop
  shadow, 82/83 game-over picture (84/85 in PAL, after the two slots PAL inserts at 78).
- `gPlayerHealthByType[3]`: player health kept per player type while another type is played.
- `gBreakableActors[11]`: hidden model actors of the shared item models (an array: as scalars the
  compiler reorders `Area_Leave`'s loads and stores).
- `gLevelBoundsMin[3]` / `gLevelBoundsMax[3]`: level bounding box min / max (`LevelBounds_Reset`,
  `LevelBounds_AddModel`); `gLevelLowestY` the lowest point (reset to -1500).
- `sSwitchOldPlayer`..`sSwitchNewHeading`: player-switch state; `sStickQuadrantTimers[4]`: stick quadrant timers.
- `gSfxVolume[9]`: `Area_ResetState` clears words 1..8 (save/audio use word 0 as the effects volume).
- `gDialogVars` fields used here: `unk_8` (timer of trigger `gTrigChironPoint8` running), `unk_C[20]`
  (cleared per area), `unk_68` (player type), `unk_6C`, `unk_70`, `unk_74`/`unk_78` (chest to
  open), `unk_7C`, `unk_8C`, `unk_90`, `unk_94` (Mnemosyne fight step), `unk_98` (water columns
  started), `unk_C8` (current item).

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `DelayLoop` | `DelayLoop` | tentative | 100000 `isqrt` calls and nothing else; PAL `boot` calls it 5 times before `osInitialize` |
| `Game_LoadSharedResources` | `Game_LoadSharedResources` | tentative | loads the models, skas and pictures kept for the whole game (tag 0) |
| `Area_SelectPlayerType` | `Area_SelectPlayerType` | tentative | sets `gPlayerType`/`gDialogVars.unk_68` by area |
| `Area_Enter` | `Area_Enter` | tentative | `Mojo_LoadLevel` + `Level_InitScripts` + player creation |
| `Game_Start` | `Game_Start` | tentative | called from `save`; creates pause object and HUD, enters area 0x2C |
| `Hud_DrawHealthBar` | `Hud_DrawHealthBar` | tentative | player bar at (18, 12), enemy bar at (18, 23) |
| `EnemyHealthBar_Create` | `EnemyHealthBar_Create` | tentative | creates `gEnemyHealthBar` (already described as the enemy health bar) |
| `Hud_Update` | `Hud_Update` | tentative | draws the whole HUD; `"Time Left: "` |
| `Hud_Create` | `Hud_Create` | tentative | object of type 9 with update `Hud_Update` |
| `Obj_SavePos` | `Obj_SavePos` | tentative | copies position and rotation to `unk_160` / `unk_F0` |
| `Obj_RestorePos` | `Obj_RestorePos` | tentative | inverse of `Obj_SavePos` |
| `AreaExit_Update` | `AreaExit_Update` | tentative | mojo kind 0x52; enters area `unk_38` |
| `TargetMarker_Update` | `TargetMarker_Update` | tentative | follows `unk_54` above its head, models 0x4E-0x51 |
| `TrailEffect_Create` | `TrailEffect_Create` | tentative | update `DrawTrailEffect` |
| `Camera_Create` | `Camera_Create` | tentative | sets `gCamera` with `Camera_SetViewRotation` |
| `Player_Switch` | `Player_Switch` | tentative | strings `"Unknown player idx free/set"` |
| `Player_ChooseAttack` | `Player_ChooseAttack` | tentative | sets the attack kind `unk_2C` |
| `Item_ShowPickup` | `Item_ShowPickup` | tentative | called by the dialog when an item count rises (`gItems[i][1]`) |
| `Warp_Update` | `Warp_Update` | tentative | mojo kind 0x53 `WARP` |
| `Player_GiveControl` | `Player_GiveControl` | tentative | restores the player type's update |
| `Player_TakeControl` | `Player_TakeControl` | tentative | sets the player type's idle update |
| `Chest_Update` | `Chest_Update` | tentative | mojo kind 0x4F/0x52 `)CHEST` |
| `Area_MakeDialogNames` | `Area_MakeDialogNames` | tentative | `"DLROOM_%d_%d"`, `"DLV%s_%d"`, `"DLCHEST_%s_%d"` |
| `MovingTrap_Update` | `MovingTrap_Update` | tentative | mojo kind 0x50 `LBBLADE`/`LBSLAB`/`LBSPIK` |
| `MnemTarget_Update` | `MnemTarget_Update` | tentative | mojo kind 0x4A `MNTARGT1-6` |
| `MnemSpout_Update` | `MnemSpout_Update` | tentative | mojo kind 0x49 `MNSPOUT1-4` |
| `MnemDoor_Update` | `MnemDoor_Update` | tentative | mojo kind 0x48 `MNDOOR1-4` |
| `MnemWater_Update` | `MnemWater_Update` | tentative | mojo kind 0x47 `MNGWATR1-6` |
| `Player_Slide` | `Player_Slide` | tentative | slope push, then walk/run animations per player type |
| `GameOver_Update` | `GameOver_Update` | tentative | game-over picture, restart in area 0x2C |
| `Player_WarpTo` | `Player_WarpTo` | tentative | same placement code as `Warp_Update` state 3 |
| `gTargetMarker` | `gTargetMarker` | tentative | `TargetMarker_Create`, cleared by `Player_DropLockOn` |
| `gBreakableActors` | `gBreakableActors` | tentative | 11 actors created by `Breakables_LoadModels` |
| `gChestDialogNames` | `gChestDialogNames` | tentative | `"DLCHEST_%s_%d"`, `Trigger_Add` names of chests |
| `gLevelBoundsMin` / `gLevelBoundsMax` | `gLevelBoundsMin` / `gLevelBoundsMax` | tentative | `LevelBounds_Reset` / `LevelBounds_AddModel` |

## Proposed atlas changes

- Made in this pass (splitting pads only, offsets and sizes kept): `Object.pad_F0` →
  `unk_F0`, `unk_F4`, `unk_F8` (rotation saved by `Obj_SavePos`); `DialogVars` (`gDialogVars`)
  `pad_8` → `unk_8` + `unk_C[20]`, `pad_70` → `unk_70`..`unk_7C` + `pad_80`, `pad_98` → `unk_98`.
- Sizes for `symbols.csv`: `gBreakableActors` 0x2C (`Object *[11]`), `gLevelBoundsMin` / `gLevelBoundsMax` 0xC,
  `sStickQuadrantTimers` 0x10, `sSwitchOldPos` / `sSwitchNewPos` 0xC, `gMenuResIds` 0xA0, `gChestDialogNames` 0x180,
  `gNpcDialogNames` 0x180, `D_800BDA98` 0x28, `gSfxVolume` 0x24.
- `strlen` (`string.h`) is unsigned: `Area_MakeDialogNames` compares its result with `sltiu`.
- `Item_ShowPickup` takes the item (`s32 item`); `dialog.c` calls it without an argument (the ROM
  has the item in `$a0`); the header keeps an unprototyped `void Item_ShowPickup();` until `dialog.c`
  passes `op->idx`.
- `ParticleGen_Create`'s 7th argument is not always an object: `MnemDoor_Update` passes 0x47E.
- Signatures that changed from the previous header: `AreaExit_Draw(Object *)` (was `void`),
  `TargetMarker_Create` / `CandidateMarker_Create` return `Object *`, `Player_Switch(Object *, Object *, s32, s32)`,
  `Obj_FadeOutUpdate(Object *)`, `Obj_StartFadeOut(Object *, s32 delay, s32 step)`,
  `PickupItem_Update(Object *)`, `PickupItem_Create` returns `Object *`, `MnemTarget_FallenUpdate(Object *)`.
  No existing caller in C breaks.

## Version differences

- `Hud_Update` (PAL): after the charge/aim gauges, `if (Dialog_CanStart(-2)) gInteractIconReady =
  1;`, and the item icon (bottom right) is drawn only once `gInteractIconReady` is set. Proposed line
  for docs/version_diffs.md: "`Hud_Update` (HUD) sets `gInteractIconReady` when
  `Dialog_CanStart(-2)` and draws the current-item icon only while it is set."
- Resource IDs (written with `RES(us, pal)`; prototypes -2 from 2006): `Game_LoadSharedResources`,
  `Hud_LoadPictures`, `Breakables_LoadModels`, `CollapsingHut_Create`, `Item_ShowPickup`, `GameOver_Update`,
  `Item_LoadIcon`; `Area_Enter` allocates 0x208B0 for the pause screens in PAL (us 0x1D9C0);
  the game-over picture slot is `gIconTable[84]` in PAL (82 elsewhere).

## Toolchain / matching notes

- A global array element loaded early in the source (`obj->unk_1C = gIconTable[23];` right after
  the function-pointer stores) gets the ROM's schedule; as a scalar the load moves to the top.
- Globals that are arrays in the original (`gBreakableActors[11]`, `gLevelBoundsMin[3]`): as scalars gcc
  reorders their loads around stores through `Object *`.
- `a = b = 0.0f` gives `mtc1 $zero` + two `swc1`; separate statements give `sw $zero`.
- Stores to `gPlayer->unk_5C/unk_60` from a loaded value before the function-pointer store
  (`unk_170`) let the load be scheduled first (`Area_Enter`, `Warp_Update`, `Player_WarpTo`).
- A `switch` on the object's state with an empty `case 0: break;` reproduces the ROM's compare
  tree (`MnemSpout_Update`).
- Two identical `if` statements in a row: the second compare only on the taken path
  (`LevelBounds_AddModel`, jump threading).
- `Item_LoadIcon` has a 0x170-byte frame without any local array (from the 46 cases); the ROM's
  0x198 needs one more `s32 unused[2]`.
- An `#if VERSION_PAL` block inside an `&&` condition matches PAL's extra test (`Hud_Update`).

## Identification pass (data)

Changes made (all versions match):
- `gIconTable+0x38C`..`gIconTable+0x444` are `gIconTable[0xE3..0x111]` (us slots; `ICON()` adds 2 in PAL from
  slot 78): `Game_LoadSharedResources` fills the sprite frames that `tu_7A8B0` reads as
  `gIconTable[ICON(n)]` (0xE9-0xF0, 0xF1-0xF4, 0xF5-0x104 flames, 0x105-0x10C wading ripple, 0x10D
  ring, 0x10E-0x111), `Serena_LoadPlayer` the aim reticles/gauges 0xE3-0xE8; Hercules' magic item
  icons `gIconTable+0xC`..`gIconTable+0x30` are `gIconTable[3..12]`. The C now indexes the table.
- `gSfxVolume` is only the effects volume (audio, save, level); the per-group kill counters are a
  separate `s32 gSpawnGroupKills[8]` indexed `[group - 1]` (enemies count kills, `Spawner_Update`
  replaces them, `Area_ResetState` clears all 8). Same code: the compiler folds the `- 1` into the
  relocation, which splat shows as `gSfxVolume`.
- `gBreakableActors+0x1C` / `gBreakableActors+0x20[3]` are `gBreakableActors[7]` / `[8..10]`. The array is not item
  models: `Breakables_LoadModels` creates one hidden actor per breakable-object model (slots 0x40-0x4A):
  `[kind]` for kinds 0..7 (drawn re-posed for type 0x20 objects by `Obj_DrawAttached`), `[8 + kind]`
  the break pieces of kinds 0..2 and `[7]` that of kind 7 (`Throwable_Fly`, `Throwable_Update`).
- `gMnemAimTarget` is an `Object *` (Mnemosyne target at the current fight step; Serena locks onto it).
- `Item_ShowPickup(s32 item)`: `dialog.c` now passes `op->idx` (the ROM has it in `$a0`; same code).
- `gLevelTable` is declared once, in `level.h`; duplicate local `extern`s in the player TUs, level,
  save and pause removed (`gMenuResIds` now only in this header).

Globals (evidence for the proposed names, see the rename map):
- `gPlayer` player object (stored by `Area_Enter` / `Player_Switch`); `gCurrentArea` current area
  (`Area_Enter`); `gPlayerType` player type ("Unknown player type:%d"); `gPlayerHealthByType[3]` health per
  player type; `gFrameCount` frame counter (`main` increments it once per frame).
- `gDialogActive` (s16) a dialog is loaded (`Dialog_LoadByName` sets, `DisplayDialog` close clears);
  `gDemoPlaying` attract demo running; `gDemoEnded` demo ended; `gGameOver` game over.
- `gPlayerInvulnTimer` player invulnerability frames (`Obj_TakeDamage` ignores hits, `ModelActor_Draw`
  counts down), `gPlayerInvulnBlink` blink while it runs; `gFallTimer` fall timer; `gAPressed` A pressed.
- `gLiftGauge` lift gauge 0..100000 (Hercules mashes A while lifting; `LiftGauge_Step` steps it,
  `Hud_DrawLiftGauge` draws it).
- `gSectorCamera` / `gSectorCameraTarget` sector camera and the player it follows; `gEnemyHealthBar` enemy health
  bar; `gDinarEffect` dinar effect; `gCandidateMarker` candidate marker (type 0x43); `sPickupItem` item shown
  on pickup; `gPauseHeapReserve` heap reserve freed for the pause screens and the game over.
- `sSwitchOldPlayer`..`sSwitchNewHeading` `Player_Switch` state (old/new player, position, type, heading);
  `gPlayerSwitchState` its returned state. `.data` `sGaugeDrainStep`..`sGameOverTimer`: statics of
  `LiftGauge_Step`, `Player_ChooseAttack`, `Warp_Update`, `Player_Slide`, `GameOver_Update`;
  `gFrontEndSkipIntro` makes the front end skip its intro after a game over.

Open: `gPauseMenu` (us 0x800B7810, 0x248 bytes) is pause's data but sits in serena's `.data`
piece: the pause piece starts at the made-up `D_800B7A50` (0x240 into `gPauseMenu`). The pause
`.data` cut should move to `gPauseMenu` (set its `tu`, delete `D_800B7A50`, `sect_split.py`;
not built here).

Sizes: a size whose end is not a label makes splat emit a pad label named from each version's own
address, which can collide with an atlas name of another version (PAL `gIconTable+0x124` with
`sSwitchOldPos` sized 0xC); such sizes were left blank.

## Object views (ObjectVars, `include/types/vars_world.h`)

- `enemyHealthBar`, `areaExit`, `targetMarker` (target and candidate markers), `fallingBlock`
  (FallingBlock_Update), `breakOnApproach` (CollapsingHut_Create/CollapsingHut_Update; its piece uses `prop.cullRange`),
  `fade` (Obj_StartFadeOut/Obj_FadeOutUpdate on any object), `pickupItem`, `warp`, `warpInPoint`,
  `breakAnim` (BreakAnim_Update), `movingTrap`, `mnemTarget`, `mnemSpout`, `mnemDoor`, `mnemWater`;
  the dinar effect uses `sprite` for its animation words; player code uses `player`.
- `dinar` (DinarVars: the sprite frame words plus `coinsLeft` 0x7C and `sfx` 0x80) and `chest`
  (ChestVars: `number` 0x48 = MOJO p7, `range` 0x54) are new here; the weapon of Weapon_Create is
  `weapon` (`types/vars_enemy.h`), GENOBJ cameras `genObjCamera` (`types/vars_actor.h`), the carried
  object's lift gauge test `throwable.liftKind`, Player_Switch's NPC trigger `npc.triggerIndex`,
  MnemDoor's rise generator `pgen.cfg.rise.spawnRadius`, the health bar's 0x54 `unk_54` (cleared,
  never read).

## Naming pass (remaining placeholders)

Names for the remaining placeholders (all tentative). Callers from the C and the us asm.

- `Game_FreeSharedResources`: `Obj_DestroyType(0)` + `Resource_FreeTag(0)`.
  Tag 0 is the game-lifetime allocation tag: `Game_Start` sets it before the pause object and
  `Game_LoadSharedResources`, which sets it again before `DinarEffect_Create`. No caller and no
  pointer to it in any version, so it is the unused counterpart of the shared loads. Type 0 is a free slot
  (`Obj_DestroyType` resets destroyed objects to type 0, `Obj_DrawAll` skips it), so the first
  call only runs `destroy` on empty slots.
- `Hud_DrawAimGauge`: `Hud_Update` calls it only for Serena (`gPlayer->vid == 5`,
  no dialog), at (275, 113) like the lift gauge, with `front` = `gAimGaugePitch` and `back` =
  `gAimGaugeTargetPitch`. `gAimGaugePitch` is the aim pitch: in the first-person cameras
  `(rotX + 7000) / 16000` (camera.c), in `Serena_Actions` the draw progress of animation 0x68.
  `gAimGaugeTargetPitch` is `|Serena_AimPitch| / 16384` to the locked target (`Serena_Update`). The red bar
  shows the target pitch and the green bar the current one. The rest of that HUD block is the aim reticle.
- `Obj_RestorePosKeepY`: `Obj_RestorePos` without y: restores x, z and the
  rotation from `prevPos` / `savedRot*`. Called after a move into a sector of kind 4
  (`Obj_InSectorKind(obj, 4)`) in thief, minotaur, wolf, actor and ares.
- `Obj_RestorePosKeepRot`: `Obj_RestorePos` without the rotation. Callers:
  `MovingTrap_Update` (player pushed by the trap), `Actor_FloorHazard` (floor kind -998), witch
  (height limits), ares, `Serena_Update`, `Wolf_Fight`.
- `AreaExit_Draw`: empty `draw` callback. `AreaExit_Update` sets it, with
  priority 7, while the player is within 700, but overwrites it with `Obj_NoOp` unless the player
  is within 350, which is the frame the area is entered. So it only marks a triggered exit.
- `Weapon_Create`: `Obj_CreateModel(model)`, no callbacks, type 0x42, scale 256,
  `vars.weapon.unk_44 = 1`. Its only caller is the warrior creator `Warrior_Create` (ares), which
  attaches it to `gActorWeaponMtx` and keeps it in `vars.warrior.weapon` (WeaponVars).
- `Player_Land`: sets y to `floorY` and clears the vertical velocity. If the player
  was falling (`groundState > 0`) it runs `Hercules_Actions(obj, 0)` (vid 1-2) or
  `Iolaus_Actions(obj, 0)` (vid 3-4) and clears `groundState`; Serena (5) gets no action call.
  Called by `Hercules_Update`, `Iolaus_Update` and `Serena_Update` when they land
  (`landed`, after the landing rumble).
- `FallingBlock_Update`: `Mojo_SetProperty` key 4, value 0x56, sets it as the
  template's `update`. It waits for the player within `range` (or starts at once when
  `range <= 0`), then shakes the screen and starts the rumble loop `SoundEmitter_Create(0x15)`
  (also used by the shock waves). After `delay` frames it moves y by `step` for `moveFrames`
  frames while shaking. At the end it stops the sound and, with `breakHealth > 0`, turns
  into a breakable (type 0x40). The prefix follows the existing view `fallingBlock`. The
  direction is the sign of `step`. No us MOJO uses kind 0x56 (checked over all 54 levels in
  `assets/extract/us/mojo`).
- `CollapsingHut_Create`: creator of actor type 0x16 (`actor_spawn`, model slot
  0x38). `ModelActor_Create(model)`, type 0x48, scale 1. For model 0x38 it adds the
  `CollapsingHut_Update` update with animation 2 and the piece model slot 0x39 (us 0x4E1). The model
  in slot 0x38 (us 0x4DF, `actor_type_load` type 0x16, ska 0x4E0) is a hut on stilts: nodes
  `leg01`, `leg02`, `roof01`, `wall01`-`wall04`, `walldoor`, `sshut01`; textures `hut2_04`,
  `hut2_06`, `beach02`-`beach04`. The piece 0x4E1 uses the same textures. No us MOJO places actor
  type 0x16.
- `CollapsingHut_Update`: when the player comes within `range` (0x54, set by
  `Actor_SetParams` from MOJO p10, default 0 for type 0x16) it plays sound 0x39 and the
  animation once (`ModelActor_AnimOnce`). At the end the piece takes the hut's rotation, becomes
  drawn and collidable and fades out (`Obj_StartFadeOut(piece, 10, 6)`), and the hut destroys itself.
- `BreakAnim_Update`: update of a break-piece actor (`gBreakableActors[7..10]`
  set by `Throwable_Fly` / `Throwable_Update`; fresh `ModelActor_Create` pieces from Hercules'
  falling rocks `RockPiece_Update` with no host). It follows `host`, plays the animation once, drops the
  host's item (`Obj_DropItem`) on the first fading frame, fades by 10 per frame and then destroys
  the host and rewinds itself (the shared piece is reused) or, without a host, destroys
  itself. It clears `gThrownObject`. View `breakAnim`.
- `Obj_HitPlayerInRange`: if `target` is alive, not invulnerable and within 450
  (`Obj_Distance(obj, target, 1, 0)`), it sets the hit flash (`unk_28 = 170`, `flashStep = 30`) and deals
  360 (`Obj_TakeDamage`). If the hit does not kill, it runs the hit reaction of the player type
  (`Hercules_TakeHit` / `Iolaus_TakeHit` / `Serena_TakeHit`) and plays sound 0x1A at most every 5 frames
  (`cooldown`). Only caller: `Mnem_RockUpdate` (`Obj_HitPlayerInRange(obj, gPlayer)`).

Kept as placeholders:
- `func_8000BE98`: `Obj_Create(6, 0, 0, 0)`, the same code in all four versions. Called by setup's
  `Game_CreateBaseObjects` between `SaveMenu_Create` (type 5) and `Camera_Create` (type 7). The object keeps
  the default `Obj_NoOp` callbacks. Only `func_8000F208` looks up type 6, and it sets them to
  `Obj_NoOp` again, so in the shipped code the object does nothing.
- `func_8000F208`: called from `Area_Enter` after `Area_ResetState`. It sets the HUD (type 9)
  priority to 15, so the HUD draws last, and clears the update/draw of the type-6 object. No
  name, because half of it is about the unknown type-6 object.
- `func_80010AB8`: empty `void (void)`, no caller and no pointer to it.
