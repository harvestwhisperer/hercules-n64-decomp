# dev-qol: open items

Gameplay complaints from reviews, what the code says causes each, and the proposed change. When an
item is done it moves to the log in `docs/qol.md` and its entry here is marked **done** with the
log section. Status: **open**, **in progress**, **done**. Line references are to `dev-qol`.

## Controls and movement

### Full run speed needs more stick than a real controller gives — done (`docs/qol.md`, batch 1; not yet tested in play)

Complaint: running-jump distance depends on stick tilt, and one jump needs full speed that worn
(even good) controllers cannot reach.

Cause: all three player updates take `mag = sqrt(x² + y²) * 0.925`, capped at 82
(`Hercules_Update`, `Iolaus_Update`, `Serena_Update`); forward speed is `stickSpeed * 19`. Full
speed needs a raw magnitude of 82 / 0.925 ≈ 89. An N64 stick reads about ±80 on an axis new,
±65–75 worn. `stickSpeed` also eases toward `mag` with a 0.34 s time constant (95% after about
1 s of running).

Jump: launch 3800, gravity 11500 less 475 while `groundState == 1` → about 0.69 s of air time;
at full speed (1558/s) about 1075 units, at raw 80 about 970 (−10%), at raw 70 about 850 (−21%).

Change: scale so full speed is reached at a raw magnitude of 72 (`STICK_SPEED_SCALE`). Walk/run
(31) and sprint (61) thresholds then come at less tilt.

### Jump on R — open

`Hercules_Jump` (also `Serena_Jump`) jumps on R only, and not in the maze rooms
(`AREA_ROOM1..ROOM20`, `AREA_ROOM21..ROOM25`, on purpose). Proposal: also jump on A when there
is nothing to interact with (`interactIcon == 0`, no readable object, no dialog to start). A
already does throw/lift/raise/grab/pick up/climb/push/read by context. Keep R.

### "Diving leap" falls straight off ledges — open

Most likely the R+B lunge: with a jump request, `Hercules_Attack` starts `ANIM_HERCULES_LUNGE`
for `attackChoice` 1, which `Hercules_AnimMove` drives at forward speed 2280 for frames 8–27 with
no vertical speed, so it carries Hercules off an edge and he drops (gravity 11500). Not yet
confirmed in play. Options: no lunge at an edge or in the air, or a vertical push as the third
punch gets (`vel[1] = 950`).

## Combat

### Melee aim — done (`docs/qol.md`, batch 1; not yet tested in play)

Complaint: no targeting, fights feel imprecise.

`D_801460C8` (`actor.c`) is read and never written (0 in retail). When set:
- the first punch and each combo follow-up turn to the nearest enemy in front
  (`Hercules_Attack`, `Hercules_ComboNext`, `Iolaus_Attack`, `Iolaus_ComboNext`;
  `Obj_FindNearestInCone`, 800–1400 range, cone 0x6000–0x7000);
- attack hit arcs are not halved (`Obj_InHitArc`; all callers are enemy hit handlers, so it
  widens the player's attacks);
- the stick no longer steers during punch animations (`Hercules_AnimMove`, `Iolaus_AnimMove`).

Change: initialise it to 1.

### Lock-on for Hercules and Iolaus — open

Serena has it (`Serena_Actions`: Z locks the nearest enemy with `Obj_FindNearest`, again cycles
with `LockOn_Next`, held 1 s releases; lock-on camera mode 1; strafe animations 0x63–0x66).
Hercules and Iolaus have the `lockTarget` field, the candidate marker (`gCandidateMarker`, nearest
enemy every 8 frames in `Hercules_Actions`/`Iolaus_Actions`), the camera-mode-1 fallback and
`Player_ChooseAttack(obj, target)`. Missing: an input (Z is their camera recenter; L is unused in
retail), facing the target while moving (no strafe animations), dropping the target on death
(`Player_DropLockOn`).

### Archery: arrows at a locked target miss above or below — done (`docs/qol.md`, batch 1; not yet tested in play)

Complaint: Serena's arrows do not hit enemies; the boss needs pixel-precise pitch on the gauge.

`Arrow_CreatePlayer` (`satyr.c`) turns a locked-on arrow toward the target (yaw) but takes its
pitch only from `aim`: the drawn bow's `gAimPitch` (green bar, `gAimGaugePitch`), or level for a
tapped B (`aim` −2). The pitch the target needs is the red bar (`gAimGaugeTargetPitch`, from
`Serena_AimPitch`). A targeted arrow flies straight (`Arrow_Update` applies no `accel` while it has
a target) and hits within `hitRadius` (80; 250 for `OBJ_TYPE_MNEM_TARGET`/`SPOUT`) of the aim
point: at 2000 units that is about ±2.3°, 2 px of the gauge.

Change: with a target and outside first person (camera mode 3), when the chosen pitch is within
`ARROW_AIM_TOLERANCE` (0x600, about 8.4°, 7 px of the gauge) of the exact pitch to the aim point,
the arrow takes the exact pitch. The gauge still matters for targets well above or below; a
tapped shot hits targets near eye level.

Open: a hint before the Titan (Mnem) fight on how the gauge works (dialog script text).

## Items

### New items are not selected — done (`docs/qol.md`, batch 1; not yet tested in play)

Complaint: the last item received is not selected; doors need the key selected by hand.

Items given by dialogs go through the three item-op loops in `Dialog_Update`/`Dialog_Choose`
(`dialog.c`); the current item is `gDialogVars.currentItem` (`%CURRINV`), shown on the HUD from
`gIconTable[ICON_HUD_ITEM]` (reloaded by `Hud_Update` when 0; `Resource_Load` caches by ID).
Change: an item gained that is listed in the inventory (`inInventory`) becomes the current item.

### Keys, runes, gems and the torch must be selected to be used — done (`docs/qol.md`, batch 1; not yet tested in play)

The door, chest and pedestal scripts test `if currentItem == ITEM_…` (`dlobj.dlg` 16, `dlchest.dlg`
11, `dlfores.dlg` 1). Count semantics: 0 never had, 1 held, −1 used (the unlock paths set −1;
the Thrace key is kept, and its "already used" branch is the same query). Change (overrides,
`us` and `pal`): those tests become `if count(ITEM_…) > 0`. The six-language logic files only
(`en2` is never loaded).

Open: the NPC trade checks (`dlroom` calfskin/cowhide, grain, teddy bear, date pie, pearl;
`dllg` cat, flour; `dlvport` oyster, net, bait; `dlvalps` rune, letter; `dlmayor` gem of dispel;
`dlvtray` cookbook). `LEATH_CHECK` picks a branch by which of two items is selected, so these
need a look one by one.

### Cycle items with the D-pad — open

The D-pad is unused in play. On D-pad left/right step through the items `Inventory_FillPage` lists
(`inInventory` and `count > 0`), set `currentItem`, clear `gIconTable[ICON_HUD_ITEM]`, show the
name (`gMessageText`). Not during dialogs or pause. Each icon stays loaded under the HUD's alloc
tag once shown (about 1.5 KB each).

## Saving

### Labyrinth runs cannot be saved or retried — open

Saving happens only through dialogs (the scribe, `dlscrib.dlg`, posting `mempakCommand`;
`Save_WriteSlot`). Game over (`GameOver_Update`) returns to the title, so a death in the maze
rooms goes back to the last scribe save. Proposal: a RAM-only checkpoint taken on area entry
(split `Save_WriteSlot` into fill and write; a fourth, unsaved slot; `Checkpoint_Restore` by
slot) and a Retry choice on game over. State outside the save file (`D_800BDA94`,
`gSpawnGroupKills`) would reset on retry. Retry text needs a line in each language's system
strings.

## Camera

### Recenter on Z, little manual control — open

Follow camera (`Camera_UpdateFollow`): Z swings behind the player (mode 7, or mode 11 through
`Camera_FindClearBehind` when blocked), Z held 2 s is the free camera (mode 9), C-right cycles
distance modes. All C buttons are taken (C-up spells, C-down dodge, C-left special, C-right
camera). Cheaper first: the `Camera_FindClearBehind` return bug (`docs/game_bugs.md`), turn rate
and idle thresholds in `gCameraModes`/`gCameraPresets`. Larger: a yaw offset on L or the D-pad.

## Design (not planned)

- Enemy variety: each enemy is its own TU (`src/game/actors/`), but this is design work.
