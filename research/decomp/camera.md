# src/game/camera — decompilation notes

## Summary

The game camera: the per-frame functions of the camera modes, the mode table and mode switch,
view-blocking tests, camera presets per sector, and the checkpoint save/restore of the camera.

Evidence:
- String `"ModifyCamera idx out of range:%d\n"` names `ModifyCamera` (applies one of 10 presets
  `gCameraPresets` to the mode table); `"couldn't find sector.id:%d\n"` (sector lookup before it);
  `"Unknown camera target object!\n"` / `"Unknown camera target obj99\n"` (`Camera_UpdateFollow`).
- The camera is the object `gCamera` (callers in main, dialog, braxis, mnem, level and the player TUs tu_6BA50, tu_66C50 and serena pass it to
  `Camera_SetMode(gCamera, mode, ...)`); `D_800BDB38` is its checkpoint copy (saved into the save
  file by `Save_WriteSlot`, restored by main with `unk_170 = gCameraModes[unk_28].unk_0`).
- `.data` table `gCameraModes`: 20 entries of 0x34 bytes (`Unk_800B4C40`), one per mode; entry 0 is
  the per-frame function (stored in the camera's `unk_170`), the rest are copied into the camera
  by `Camera_SetMode`. Functions in it: `Camera_UpdateFollow` (default follow camera), `func_8002A230`,
  `func_80029FE0`, `func_8002BD70`, `func_8002C6B4` (mode 11), `func_8002CB28`,
  `func_8002C1C8`, `func_8002BFF4`.
- All per-frame functions end in `Camera_SetViewRotation(cam)` (tu_13540: builds the view rotation from
  the object's angles `unk_4/8/C` and position `unk_FC`) and set `gCameraFov` (field of view in
  degrees: 27, 40, 55) in some modes.
- `D_800BDA34` / `D_800C8170` (pitch fraction / negated pitch) written by the stick-steered modes.

Camera object fields (on `Object`): `unk_4/8/C` pitch/yaw/roll; `unk_FC` position; `unk_28` mode
(-1 forces the next `Camera_SetMode`); `unk_2C` target object; `unk_30/34/38` aim offset from the
target; `unk_3C` current distance; `unk_40` wanted pitch, `unk_44` wanted yaw relative to the
target heading; `unk_48` yaw turn rate (0x8000 = 1.0); `unk_4C/50/54` offset from the aim point
(ints); `unk_58` snap flag; `unk_5C` wanted distance; `unk_60` angle threshold; `unk_64`
previous mode; `unk_68` result of `func_8002C4B4`; `unk_6C/70` pitch/yaw settled (mode 18);
`unk_78` look height; `unk_7C` z offset; `unk_80` second object (eye / dialog partner); `unk_84`
first-frame flag; `unk_E4/E8/EC` (mode 0) player position as ints.

Data of the TU: `gCameraModes` mode table; `D_800B5050` (Vec3f) point the camera looks at while
`D_800B53F8` is set (also read by tu_0A450 and tu_72FD0), `D_800B5074` its frame countdown;
`D_800B505C/60` preset thresholds; `D_800B5064` blocked-frame count; `D_800B5068`; `D_800B506C`
mode to return to; `D_800B5078` (player hidden by `Player_TakeControl` in modes 7/8);
`gCameraPresets[10]` presets; `D_800B5144`, `D_800B5204`, `D_800B52C4` (f32[16][3] camera offsets);
`D_800B5384` current offsets; `D_800B5388` (f32[9][3] ray offsets); `D_800B53FC`.
`.bss`: `D_80145F10` (f32[3] smoothed target, `func_8002BD70`), `D_80145FC0..CC` (four
distances by player speed), `D_80145FD0` (f32[3] clear camera position for mode 11).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `func_80029FE0` | mode fn: stick turns the player (pitch -7000..9000), camera eases to the head; fov 27 | table | matching | — |
| `func_8002A230` | mode fn: same, camera at the head; fov 40 | table | matching (with `gContStickX/Y` as `s32[4]`) | — |
| `func_8002A3A0` | is the point behind the player (first distance, +300 up) in clear view of the player (`Collision_SegmentBlocked`) | `Camera_UpdateFollow` | matching | — |
| `Camera_UpdateFollow` | default follow mode fn: mode changes (7/8 look-behind, 9 free, C-button view via `func_8002C4B4`), distance by player speed, quaternion slerp orbit, pull-in via `func_8002B1D8` | table | NON_MATCHING: the two turn-rate divisions (`unk_48/32768`, table `unk_2C/32768`) are scheduled in the other order (17 insns) | `Camera_UpdateFollow` (tentative) |
| `func_8002B1D8` | view test from camera to aim; when blocked tries 16 offsets, returns 0 clear / 1 none helps (mode 2) / 2 offset found (mode 11) / 3 | `Camera_UpdateFollow` | matching | — |
| `func_8002B520` | casts 9 rays (`D_800B5388`, rotated to the view) from `from` to `to` with `Collision_SegmentBlocked`; returns 0 or 1 + blocked ray; optional matrix and first ray start out | `func_8002B1D8`, `func_8002C4B4` | matching | — |
| `Camera_SetMode` | switch camera mode: copies the table entry, sets `unk_170`, player target, distances | ~30 (main, dialog, braxis, mnem, level, tu_0A450, player TUs tu_6BA50/tu_66C50/serena) | NON_MATCHING: ROM's compare trees test 7, then `< 8`, before 9 / 13; plain if/else gives a shorter tree | `Camera_SetMode` (tentative) |
| `func_8002BD70` | mode fn: camera at `unk_80`, looks at a 1/4-smoothed `unk_2C` | table | matching | — |
| `func_8002BFF4` | mode fn: camera beyond the player seen from `gBoss`, looks at the boss; fov 55 | table | matching | — |
| `func_8002C1C8` | mode fn (18): eases to the player, turning until each angle is within 12 | table | matching | — |
| `func_8002C4B4` | places the camera behind a target, pulling in until the view is clear; returns 0 | `Camera_UpdateFollow` | matching | — |
| `func_8002C6B4` | mode 11 fn: moves to `D_80145FD0`, then back to the previous mode (9 with button 0x2000) | table | matching | — |
| `func_8002CB28` | mode fn: camera at `unk_80` looking at `unk_2C`; area 18 stops the blocking object | table | matching | — |
| `func_8002CD58` | FALSE for modes 3,4,5,8,12,18 | `Serena_Actions` | matching | — |
| `Camera_Save` | save camera object + globals to the checkpoint copies | `Warp_Update`, `func_80019684`, `func_8002CFDC` | matching | `Camera_Save` (tentative) |
| `Camera_Restore` | restore them | `Game_Update`, `Warp_Update`, `func_80019684` | matching | `Camera_Restore` (tentative) |
| `func_8002CFDC` | save, then switch to the area camera object (`gGenObjCameras[]`) with `unk_2C == id` (not in area 44) | `Game_Update` | matching | — |
| `func_8002D0CC` | fixed-camera fn: views from the object turned around | `func_8002CFDC`, `FrontEnd_Update`, `StoryPicture_Init` | matching | — |
| `Camera_SetSectorPreset` | find sector by id in `gSectors`, `ModifyCamera(sector.unk_10)` | player TUs: `Iolaus_UpdateSector` (tu_66C50), `Hercules_UpdateSector` (tu_6BA50), `Serena_UpdateSector` | matching | `Camera_SetSectorPreset` (tentative) |
| `ModifyCamera` | apply preset 0-9 to the mode table (entries 2, 7, 9) and the camera | `Camera_SetSectorPreset`, `Area_Enter`, the same three player functions | matching | (named) |
| `func_8002D430` | mode 2, fov 45 | `Iolaus_Actions` (tu_66C50), `Hercules_Actions` (tu_6BA50) | matching | — |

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
  `gContPressed[4]`), read as `[0]`; `func_8002A230`, `Cont_Read` and `Dialog_Update` match.
- `D_800BDA34`: changed in `tu_0A450.h` from `s32` to `f32` (stored with `swc1` by the camera, passed
  as a float argument to `func_8000A8E8`; main.c's `= 0` still matches). Please confirm.
- Sizes: `gCameraModes` 0x410 (`Unk_800B4C40[20]`), `D_800B5050` 0xC (`Vec3f`), `gCameraPresets` 0xC8
  (`Unk_800B507C[10]`), `D_800B5144`/`D_800B5204`/`D_800B52C4` 0xC0 each (`f32[16][3]`),
  `D_800B5388` 0x6C (`f32[9][3]`; `D_800B538C`, `D_800B5390` are inside it), `D_80145F10` 0xC
  (`D_80145F14`/`D_80145F18` are its elements), `D_80145FD0` 0xC.
- Made in this pass (pad splits/new types, layout unchanged): `Unk_800B4C40` fields in place of
  `pad_4`; new `Unk_800B507C`; `Object.unk_E4/E8/EC` (+ `pad_F0`) and `Object.unk_160[3]` (player's
  previous position: the camera uses `Vec3_Distance(unk_160, unk_FC)` as speed).
- New prototypes: `Camera_SetViewRotation(Object *)` in tu_13540.h, `Collision_SegmentBlocked(f32 *, f32 *)` in
  collision.h (returns nonzero when the segment is blocked; sets `D_800BD9D4` to the hit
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
- `func_8002B1D8`: one variable is both the "blocked" flag and the later loop index (shared
  register `$s1`).
- `func_8002C6B4`: one `dist` variable for two square roots; a two-way call argument is two calls.
- Unused locals pad several frames (`f32 unused[3]`, `f32 unused1[4]`, `f32 unused2[12]`).
- `Camera_UpdateFollow` transforms with `+ (f64)m[3][i]` (double add of the translation row).
