# src/game/gfx/camera — decompilation notes

## Summary

The game camera: the per-frame functions of the camera modes, the mode table and mode switch,
view-blocking tests, camera presets per sector, and the checkpoint save/restore of the camera.

Evidence:
- String `"ModifyCamera idx out of range:%d\n"` names `ModifyCamera` (applies one of 10 presets
  `gCameraPresets` to the mode table); `"couldn't find sector.id:%d\n"` (sector lookup before it);
  `"Unknown camera target object!\n"` / `"Unknown camera target obj99\n"` (`Camera_UpdateFollow`).
- The camera is the object `gCamera` (callers in main, dialog, braxis, mnem, level and the player TUs tu_6BA50, tu_66C50 and serena pass it to
  `Camera_SetMode(gCamera, mode, ...)`); `gSavedCamera` is its checkpoint copy (saved into the save
  file by `Save_WriteSlot`, restored by main with `unk_170 = gCameraModes[unk_28].unk_0`).
- `.data` table `gCameraModes`: 20 entries of 0x34 bytes (`CameraMode`), one per mode; entry 0 is
  the per-frame function (stored in the camera's `unk_170`), the rest are copied into the camera
  by `Camera_SetMode`. Functions in it: `Camera_UpdateFollow` (default follow camera), `Camera_UpdateFirstPerson`,
  `Camera_UpdateAim`, `Camera_UpdateFromEyeSmooth`, `Camera_UpdateMoveToClear` (mode 11), `Camera_UpdateFromEye`,
  `Camera_UpdateApproach`, `Camera_UpdateBoss`.
- All per-frame functions end in `Camera_SetViewRotation(cam)` (tu_13540: builds the view rotation from
  the object's angles `unk_4/8/C` and position `unk_FC`) and set `gCameraFov` (field of view in
  degrees: 27, 40, 55) in some modes.
- `gAimGaugePitch` / `gAimPitch` (pitch fraction / negated pitch) written by the stick-steered modes.

Camera object fields (on `Object`): `unk_4/8/C` pitch/yaw/roll; `unk_FC` position; `unk_28` mode
(-1 forces the next `Camera_SetMode`); `unk_2C` target object; `unk_30/34/38` aim offset from the
target; `unk_3C` current distance; `unk_40` wanted pitch, `unk_44` wanted yaw relative to the
target heading; `unk_48` yaw turn rate (0x8000 = 1.0); `unk_4C/50/54` offset from the aim point
(ints); `unk_58` snap flag; `unk_5C` wanted distance; `unk_60` angle threshold; `unk_64`
previous mode; `unk_68` result of `Camera_FindClearBehind`; `unk_6C/70` pitch/yaw settled (mode 18);
`unk_78` look height; `unk_7C` z offset; `unk_80` second object (eye / dialog partner); `unk_84`
first-frame flag; `unk_E4/E8/EC` (mode 0) player position as ints.

Data of the TU: `gCameraModes` mode table; `gCameraHoldPos` (Vec3f) point the camera looks at while
`gCameraHold` is set (also read by tu_0A450 and tu_72FD0), `gCameraHoldFrames` its frame countdown;
`sCameraTurnMinSpeed/60` preset thresholds; `sCameraBlockedFrames` blocked-frame count; `sCameraRecenterBlocked`; `sCameraReturnMode`
mode to return to; `sCameraTookControl` (player hidden by `Player_TakeControl` in modes 7/8);
`gCameraPresets[10]` presets; `sCameraOffsetsDefault`, `sCameraOffsetsAlt`, `sCameraOffsetsBehind` (f32[16][3] camera offsets);
`sCameraOffsets` current offsets; `sCameraRayOffsets` (f32[9][3] ray offsets); `sCameraAutoTurn`.
`.bss`: `sCameraSmoothTarget` (f32[3] smoothed target, `Camera_UpdateFromEyeSmooth`), `sCameraDist0..CC` (four
distances by player speed), `sCameraClearPos` (f32[3] clear camera position for mode 11).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Camera_UpdateAim` | mode fn: stick turns the player (pitch -7000..9000), camera eases to the head; fov 27 | table | matching | — |
| `Camera_UpdateFirstPerson` | mode fn: same, camera at the head; fov 40 | table | matching (with `gContStickX/Y` as `s32[4]`) | — |
| `Camera_BehindPlayerClear` | is the point behind the player (first distance, +300 up) in clear view of the player (`Collision_SegmentBlocked`) | `Camera_UpdateFollow` | matching | — |
| `Camera_UpdateFollow` | default follow mode fn: mode changes (7/8 look-behind, 9 free, C-button view via `Camera_FindClearBehind`), distance by player speed, quaternion slerp orbit, pull-in via `Camera_ResolveBlockedView` | table | matching (both turn rates converted through one float local, `rate`) | `Camera_UpdateFollow` (tentative) |
| `Camera_ResolveBlockedView` | view test from camera to aim; when blocked tries 16 offsets, returns 0 clear / 1 none helps (mode 2) / 2 offset found (mode 11) / 3 | `Camera_UpdateFollow` | matching | — |
| `Camera_RaysBlocked` | casts 9 rays (`sCameraRayOffsets`, rotated to the view) from `from` to `to` with `Collision_SegmentBlocked`; returns 0 or 1 + blocked ray; optional matrix and first ray start out | `Camera_ResolveBlockedView`, `Camera_FindClearBehind` | matching | — |
| `Camera_SetMode` | switch camera mode: copies the table entry, sets `unk_170`, player target, distances | ~30 (main, dialog, braxis, mnem, level, tu_0A450, player TUs tu_6BA50/tu_66C50/serena) | matching (the mode 9 and mode 13 tests are `switch`es with `case 2: case 7: default:` sharing the default body: the three-node tree gives the ROM's `== 7`, `< 8`, `== N`; mode 9 stores `sCameraDist0..3` in that order via one chained assignment) | `Camera_SetMode` (tentative) |
| `Camera_UpdateFromEyeSmooth` | mode fn: camera at `unk_80`, looks at a 1/4-smoothed `unk_2C` | table | matching | — |
| `Camera_UpdateBoss` | mode fn: camera beyond the player seen from `gBoss`, looks at the boss; fov 55 | table | matching | — |
| `Camera_UpdateApproach` | mode fn (18): eases to the player, turning until each angle is within 12 | table | matching | — |
| `Camera_FindClearBehind` | places the camera behind a target, pulling in until the view is clear; returns 0 | `Camera_UpdateFollow` | matching | — |
| `Camera_UpdateMoveToClear` | mode 11 fn: moves to `sCameraClearPos`, then back to the previous mode (9 with button 0x2000) | table | matching | — |
| `Camera_UpdateFromEye` | mode fn: camera at `unk_80` looking at `unk_2C`; area 18 stops the blocking object | table | matching | — |
| `Camera_CanLockOn` | FALSE for modes 3,4,5,8,12,18 | `Serena_Actions` | matching | — |
| `Camera_Save` | save camera object + globals to the checkpoint copies | `Warp_Update`, `Area_ChangeStep`, `Camera_UseAreaCamera` | matching | `Camera_Save` (tentative) |
| `Camera_Restore` | restore them | `Game_Update`, `Warp_Update`, `Area_ChangeStep` | matching | `Camera_Restore` (tentative) |
| `Camera_UseAreaCamera` | save, then switch to the area camera object (`gGenObjCameras[]`) with `unk_2C == id` (not in area 44) | `Game_Update` | matching | — |
| `Camera_UpdateFixed` | fixed-camera fn: views from the object turned around | `Camera_UseAreaCamera`, `FrontEnd_Update`, `StoryPicture_Init` | matching | — |
| `Camera_SetSectorPreset` | find sector by id in `gSectors`, `ModifyCamera(sector.unk_10)` | player TUs: `Iolaus_UpdateSector` (tu_66C50), `Hercules_UpdateSector` (tu_6BA50), `Serena_UpdateSector` | matching | `Camera_SetSectorPreset` (tentative) |
| `ModifyCamera` | apply preset 0-9 to the mode table (entries 2, 7, 9) and the camera | `Camera_SetSectorPreset`, `Area_Enter`, the same three player functions | matching | (named) |
| `Camera_ResetDefault` | mode 2, fov 45 | `Iolaus_Actions` (tu_66C50), `Hercules_Actions` (tu_6BA50) | matching | — |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Camera_SetMode` | `Camera_SetMode` | tentative | sets `unk_28` mode and `unk_170` from the mode table; every caller passes `gCamera` |
| `Camera_UpdateFollow` | `Camera_UpdateFollow` | tentative | default mode function, orbit/follow logic |
| `Camera_Save` | `Camera_Save` | tentative | copies the camera into the checkpoint globals saved by `Save_WriteSlot` |
| `Camera_Restore` | `Camera_Restore` | tentative | inverse of the above |
| `Camera_SetSectorPreset` | `Camera_SetSectorPreset` | tentative | sector id → `ModifyCamera` |
| `gCameraModes` | `gCameraModes` | tentative | per-mode table, entry 0 = per-frame function |
| `gCameraPresets` | `gCameraPresets` | tentative | `ModifyCamera` index, bounds 10 |
| `gCamera` | `gCamera` | tentative | the camera object (other TU's global) |
| `gCameraFov` | `gCameraFov` | tentative | field of view in degrees (`tanf` in main) |

## Proposed atlas changes

- Applied: `gContStickX` / `gContStickY` are `s32[4]` (per controller, 0x10 apart like
  `gContPressed[4]`), read as `[0]`; `Camera_UpdateFirstPerson`, `Cont_Read` and `Dialog_Update` match.
- `gAimGaugePitch`: changed in `tu_0A450.h` from `s32` to `f32` (stored with `swc1` by the camera, passed
  as a float argument to `Hud_DrawAimGauge`; main.c's `= 0` still matches). Please confirm.
- Sizes: `gCameraModes` 0x410 (`CameraMode[20]`), `gCameraHoldPos` 0xC (`Vec3f`), `gCameraPresets` 0xC8
  (`CameraPreset[10]`), `sCameraOffsetsDefault`/`sCameraOffsetsAlt`/`sCameraOffsetsBehind` 0xC0 each (`f32[16][3]`),
  `sCameraRayOffsets` 0x6C (`f32[9][3]`; `sCameraRayOffsets+0x4`, `sCameraRayOffsets+0x8` are inside it), `sCameraSmoothTarget` 0xC
  (`sCameraSmoothTarget+0x4`/`sCameraSmoothTarget+0x8` are its elements), `sCameraClearPos` 0xC.
- Made in this pass (pad splits/new types, layout unchanged): `CameraMode` fields in place of
  `pad_4`; new `CameraPreset`; `Object.unk_E4/E8/EC` (+ `pad_F0`) and `Object.unk_160[3]` (player's
  previous position: the camera uses `Vec3_Distance(unk_160, unk_FC)` as speed).
- New prototypes: `Camera_SetViewRotation(Object *)` in tu_13540.h, `Collision_SegmentBlocked(f32 *, f32 *)` in
  collision.h (returns nonzero when the segment is blocked; sets `gSegmentHitObject` to the hit
  object), new header `tu_72FD0.h` with `Player_FindAimTarget(Object *, s32, s32)`.

## Version differences

None (no camera function differs in `research/version_map/`); all four versions build OK.

## Toolchain / matching notes

- `ABS()` from macros.h (`x >= 0 ? x : -x`) gives the MIPS abs pattern `bgez x; move d,x; subu d,$0,d`;
  `if (d < 0) d = -d` gives `bltzl` instead. Both appear in this TU.
- A float constant loaded before a branch but stored after it (fov 27/55) comes from a local set
  before the `if` (`fov = 55.0f; ... gCameraFov = fov;`).
- `ModifyCamera`: the case value of a `switch` is propagated (`gCameraModes[i].unk_2C` in `case 2`
  becomes a constant address); temporaries for the preset values keep them in registers.
- `Camera_ResolveBlockedView`: one variable is both the "blocked" flag and the later loop index (shared
  register `$s1`).
- `Camera_UpdateMoveToClear`: one `dist` variable for two square roots; a two-way call argument is two calls.
- Unused locals pad several frames (`f32 unused[3]`, `f32 unused1[4]`, `f32 unused2[12]`).
- `Camera_UpdateFollow` transforms with `+ (f64)m[3][i]` (double add of the translation row).

## Identification pass (data)

- Mode table (ROM dump): `unk_4` is 13, 0 or -1 (`>= 0`: target `Obj_FindType(13)`); `unk_8/C/10`
  the aim offset (0, 300 or 180..349, 0); `unk_14[4]` distances; `unk_24` pitch, `unk_28` yaw
  (0x8000 = behind); `unk_2C` turn rate (0x8000 = 1); `unk_30` turn angle (0x5400 typical).
  Field names in the fields map (`CameraMode` → `CameraMode`, `CameraPreset` → `CameraPreset`).
- Preset `unk_10`/`unk_12` (30/10 or 1/0) go to `sCameraTurnMinSpeed` (minimum player speed for turning)
  and `sCameraTurnIdleFrames` (frames of slow movement, counted in `gStickIdleFrames` by the player TUs).
- `sCameraDist0..CC` stay four scalars: as an `s32[4]` five camera functions stop matching.
- Sizes: `gCameraModes` 0x410, `gCameraPresets` 0xC8, `gCameraHoldPos` 0xC, the three offset tables
  0xC0, `sCameraRayOffsets` 0x6C, `sCameraSmoothTarget`/`sCameraClearPos` 0xC.
- `gCameraHold` (set by B for 80 frames, when blocked, in modes 7/8; holds the distance and
  the look point `gCameraHoldPos`) and `sCameraAutoTurn` are not named: their purpose is not clear enough.

## Object vars views

`CameraVars` (`vars.camera`, `include/types/vars_actor.h`) for gCamera / gSavedCamera:
`target` 0x2C and `eye` 0x80 are `Object *`, aim offset, distance, pitch/yaw, turn rate, camera offset,
mode bookkeeping (snap, prevMode, firstFrame, settled flags). Camera_UseAreaCamera copies a whole GENOBJ
camera over gCamera; it finds the GENOBJ camera by `vars.genObjCamera.id`
(GenObjCameraVars: `id` 0x2C, `kind` 0x30, `path` 0x38; MOJO p0, p1, p3 of MOJO kind 0x57).
Player words read here go through `PlayerVars` (`groundState`, `actionState`).

## Naming pass (remaining placeholders)

Mode numbers from the ROM dump of `gCameraModes` (entry 0 = per-frame function): 0-2, 5-9, 13-17 =
`Camera_UpdateFollow`; 3 = `Camera_UpdateFirstPerson`; 4 = `Camera_UpdateAim`; 10 = `Camera_UpdateFromEyeSmooth`; 11 =
`Camera_UpdateMoveToClear`; 12 = `Camera_UpdateFromEye`; 18 = `Camera_UpdateApproach`; 19 = `Camera_UpdateBoss`. The C-right
button (`Game_Update`, `gContPressed & 1`) cycles 1 → 2 → 3 → 2 for Hercules/Iolaus and
2 → 3 → 4 → 2 for player type 5 (Serena), so mode 4 is Serena's only.

- `Camera_UpdateAim` (tentative): mode 4. Stick (dead zone 10) turns the player,
  pitch clamped -7000..9000, writes `gAimPitch`/`gAimGaugePitch`; camera moves to the player's head
  (+300) and eases its angles (`AngleApproach` 2/3); fov 27 (zoomed); `Player_FindAimTarget(cam, 14,
  30)` fills `gAimTarget`, which `Serena_Actions` reads for its first-person bow shot.
- `Camera_UpdateFirstPerson` (tentative): mode 3. Same stick steering
  (`DivPow2(stick, 3) * 80`), camera exactly at the player's head, fov 40, no aim target: the
  first-person look view.
- `Camera_BehindPlayerClear` (tentative): TRUE when the segment from the point
  `sCameraDist0` behind the player (+300 up) to the player is not blocked
  (`Collision_SegmentBlocked`). Only caller `Camera_UpdateFollow`, when switching to look-behind mode 7:
  if not clear, it goes to mode 11 via `Camera_FindClearBehind`.
- `Camera_ResolveBlockedView` (tentative): tests the view from the camera to the
  aim point (`Camera_RaysBlocked`), counts blocked frames in `sCameraBlockedFrames`, and while blocked
  tries 16 offsets (`sCameraOffsets`/`sCameraOffsetsBehind`) for a clear spot: found → mode 11 with
  `sCameraClearPos`; none → mode 2. Only caller `Camera_UpdateFollow`.
- `Camera_UpdateFromEyeSmooth` (tentative): mode 10, set for sector cameras
  (`gSectorCamera` as eye; game.c GENOBJ camera kind 1, dialog end) and by dialog camera scripts.
  Camera placed at `vars.camera.eye`, looking at a 1/4-per-frame smoothed `vars.camera.target`
  (`sCameraSmoothTarget`, snapped on `firstFrame`).
- `Camera_UpdateBoss` (tentative): mode 19, set only by the mnemlair trigger
  `MnemLair_TriggerUpdate`. Camera on the line from `gBoss` through the player, 600 beyond the player, at
  y = -700, looking at the boss (+800); fov 55. Position is computed around the world origin
  (no `gBoss->worldPos` added), so it assumes the boss stands at x = z = 0.
- `Camera_UpdateApproach` (tentative): mode 18 (no direct `Camera_SetMode(…, 18)`
  in code: only through dialog camera data). Eases x/y by 1/4 and z by 1/8 towards the player
  (z `backZ` behind, y `lookHeight` up), turning to look at the player; once pitch/yaw is within 12
  of 0, that angle is held at 0 (facing +Z, level).
- `Camera_FindClearBehind` (tentative): writes into `out` a position behind
  `target` (aim point + `-dist` along its heading), starting at `sCameraDist0 - 100` and pulling in by
  100 (down to 90) until `Camera_RaysBlocked(out, aim, …, alt = gCamera->worldPos)` is clear; at 90
  and still blocked, uses 20 behind / 200 up. Returns 0 always (stored in `jumpToClear`). Only caller
  `Camera_UpdateFollow` (look-behind with a blocked view), followed by mode 11.
- `Camera_UpdateMoveToClear` (tentative): mode 11. Moves towards
  `sCameraClearPos` (step 1 / 2/7 or 1/2 / 0.667), looking at the target; on arrival returns to
  `sCameraReturnMode` (mode 9 while Z (0x2000) is held) and gives control back to the player.
- `Camera_UpdateFromEye` (tentative): mode 12, set on player death
  (`Hercules_Die`, `Serena_Die`, Iolaus) and by GENOBJ cameras of kind 0 (`Camera_SetMode` case 12
  makes the eye the camera itself, so it stays in place). Camera at `vars.camera.eye`, looking at
  `vars.camera.target`; in area 18 (while `gFallTimer == -50`) an object between eye and player is
  hidden and loses collision.
- `Camera_CanLockOn` (tentative): FALSE for modes 3, 4, 5, 8, 12, 18, else TRUE.
  Only caller `Serena_Actions` (twice): gates the Z lock-on and its release from switching the camera
  to mode 1 / 2 (no lock-on camera in first person, aim, death, look-behind, …).
