# src/game/world/pushblock — decompilation notes

## Summary

One function: the per-frame callback (`unk_170`) of object type 0x23, a pushable object
(block/crate). Set up by `PushBlock_Init` (`tu_304C0`: type 0x23, `unk_170 = PushBlock_Update`, health
100, `unk_128 = 175`, `unk_12C = 300`, `unk_C0 = 1`), also called directly by `level/OlympusBlock_Update`.

Behaviour (evidence for "pushed"): while `unk_30` is set, `unk_60` counts down; when it reaches 1
the object gets velocity `0x600` along heading `unk_9C` (`MulSin`/`MulCos`,
components below 16 snapped to 0), friction `accel = -vel` (x/z), and a random scrape sound
0x34/0x35; if the player character (`gPlayer->unk_10`) is 3 or 4, effect 0x82 plays. Each
frame it applies `accel` (`Obj_ApplyAccel`) and `vel` (`Obj_ApplyVelocity`), zeroes an axis whose
sign flipped (stop instead of reversing), and while moving runs the collision/floor step
`Obj_MoveAndLand` with `gFloorY` = floor height in/out (`unk_138`), keeping `unk_FC[1]` on the
floor. When the collision sets `gWallObject` it stops; when it hit an object with
`unk_8C == -999` (`gFloorObject`) it sets update/`unk_170` to `Obj_NoOp` and destroys itself.
After stopping it settles onto the floor once (`unk_34`).

In area `gCurrentArea == 0x12` the three objects `gOlympusBlock1`, `gOlympusBlock2`, `gOlympusBlock3`
(from `tu_66480`'s level state) are special: pushed straight along ±z depending on the player's
heading (|heading| <= 0x2000 → 0, >= 0x6000 → 0x8000, otherwise not at all), with speed scaled
down linearly by how far the heading is from the axis, collision size 125/50, and no gravity on
the first push (`unk_94`); others get gravity `accel[1] = -11500`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `PushBlock_Update` | pushable object per-frame update (above) | `unk_170` from `PushBlock_Init`; `level/OlympusBlock_Update` | matching | `PushBlock_Update` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `PushBlock_Update` | `PushBlock_Update` | tentative | behaviour: pushed slide with friction and scrape sounds, falls to floor |
| `PushBlock_Init` | `PushBlock_Init` | tentative | sets type 0x23 and this callback |

## Proposed atlas changes

- `Object.vel[3]` (0x108) / `accel[3]` (0x114) named (from `Obj_ApplyVelocity` / `Obj_ApplyAccel`),
  `unk_94`, `unk_98` (compared as an int height with `unk_FC[1]`), `unk_9C` (push heading),
  `unk_128`/`unk_12C` (collision size), `unk_138` (floor height) split out of pads.
- `gFloorObject`: `Object *` (set by `Obj_MoveAndLand` to the object collided with); `gFloorY`
  `f32` floor height for `Obj_MoveAndLand`; `gWallObject` `s32` (blocked flag from
  `Obj_MoveAndLand`; its `tu` column is blank).

## Toolchain / matching notes

- The three separate `8192.0f` pool entries come from `if (dir) scale = (heading - 24576.0f) /
  8192.0f; else scale = (8192.0f - heading) / 8192.0f;` (full expression per branch).
- `dir` assigned inside each branch (`dir = 0; ... else if ... dir = 1; ... else dir = -1;`)
  puts the assignments in the branch delay slots as in the ROM. `dir` and `heading` are
  uninitialised outside area 0x12 (original behaviour; only read for the special objects).
- `obj->vel[0] = obj->vel[2] = 0.0f` (chained) gives the `mtc1 $zero` + two `swc1`.

## Identification pass

TU name proposed: `src/game/world/pushblock` (its only function is the push-block update, type 0x23).

## Object vars views

`PushBlockVars` (`vars.pushBlock`): `pushRequested`, `sliding`, `pushDelay`, `pushHeading` (set by the
player push code), `olympus` sub-union at 0x94 (`noGravity` here; `zone` for gOlympusBlock1..3 in
level.c OlympusBlock_Update), `maxY`. gFloorObject is read through `PropVars.floorKind`.
