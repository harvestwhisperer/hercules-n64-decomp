# src/game/world/motion — object motion and angle helpers

## Summary

Ten small utility functions used all over the game code: 16-bit angle wrapping and easing, object
movement by velocity/acceleration over the frame time, a countdown timer on `Object.unk_20`,
integer power, world-to-screen projection, and a direction/distance helper.

- Frame time: `gDeltaTicks` (s32, "time elapsed this frame") with a `/ 100.0f` scale, and
  `gDeltaTime` (f32, written by tu_19450 `Frame_Advance` from the frame time and clamped).
- Projection: subtract the position of the camera object (`gCamera->unk_FC`), rotate by the view
  matrix `gViewRot`, then `x * f / z + 160`, `120 - y * f / z` with `f = gProjScale`: a 320x240
  screen.
- Object fields evidenced here: `0x108` f32[3] velocity, `0x114` f32[3] acceleration (both scaled
  by `dt / 100`), `0x008` heading (16-bit angle; `Obj_SetForwardSpeed` sets velocity x/z to
  `speed * sin/cos(heading)`), `0x020` a generic countdown timer (`Obj_TickTimer` is called from 14
  functions in audio, dialog, level, pause, save, tu_13540, tu_6BA50, tu_7A8B0, not only sound emitters).
- No `.data`/`.bss`. `.rodata` `0x80001820..0x8000183F`: the five float literals
  (100, 100, 0.001, 160, 120) plus 12 bytes of zero padding; emitted by the C.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `AngleApproach(target, angle, steps)` | `wrap(angle + wrap(target - angle) / steps)`, steps <= 0 -> 1 | 36 functions (ares, braxis, camera, minotaur, npc, tu_304C0, tu_4A0E0, ...) | matching | `AngleApproach` (tentative) |
| `WrapAngleS16` | `angle & 0xFFFF` to -0x8000..0x7FFF | 30 functions | matching | (already named) |
| `Obj_ApplyVelocity(obj)` | `pos += vel * dt / 100` | 46 functions | matching | `Obj_ApplyVelocity` (tentative) |
| `Obj_ApplyAccel(obj)` | `vel += accel * dt / 100` | 4 (level, tu_0A450, tu_56610, tu_63160) | matching | `Obj_ApplyAccel` (tentative) |
| `Obj_ApplyVelocityDt(obj)` | `pos += vel * gDeltaTime` | 9 (tu_0A450, tu_4A0E0, tu_66C50, tu_6BA50, tu_72FD0) | matching | — |
| `Obj_SetForwardSpeed(obj, speed)` | `vel.x = speed*sin(heading)`, `vel.z = speed*cos(heading)` | 10 | matching | `Obj_SetForwardSpeed` (tentative) |
| `Obj_TickTimer(obj)` | `obj->unk_20 -= dt; return obj->unk_20 <= 0` | 14 | matching | `Obj_TickTimer` (tentative) |
| `ipow` | integer power by repeated multiply | `ftoa` (string) | matching | (already named) |
| `WorldToScreen(pos, out)` | world point -> screen x, y, depth (s32[3]) | tu_304C0 `Obj_UpdateVisible`, tu_7A8B0 `Weather_Draw` | matching | `WorldToScreen` (tentative) |
| `Vec3_AimAngles(from, to, delta, angles)` | `delta = to - from`; angles = {-atan2s(dy, horiz), atan2s(dx, dz), 0}; returns `Vec3_Distance(from, to)` (distance) | tu_7A8B0 `LightningBolt_Update`, `IceBeam_Update` | matching | — |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `AngleApproach` | `AngleApproach` | tentative | eases an angle towards a target by 1/steps |
| `Obj_ApplyVelocity` | `Obj_ApplyVelocity` | tentative | pos += vel * dt / 100 |
| `Obj_ApplyAccel` | `Obj_ApplyAccel` | tentative | vel += accel * dt / 100 |
| `Obj_SetForwardSpeed` | `Obj_SetForwardSpeed` | tentative | velocity from speed and heading |
| `Obj_TickTimer` | `Obj_TickTimer` | tentative | countdown on unk_20 by frame time |
| `WorldToScreen` | `WorldToScreen` | tentative | camera-relative, view rotation, perspective to 320x240 |
| `Vec3_Distance` (tu_304C0) | `Vec3_Distance` | tentative | sqrtf of squared difference (asm read only) |

## Proposed atlas changes

- `Object` (`types/object.h`), split pads (done here, offsets and size unchanged):
  `pad_4[0xC]` -> `pad_4[4]`, `s32 unk_8` (heading), `pad_C[4]`; `pad_108[0x28]` ->
  `f32 unk_108[3]` (velocity), `f32 unk_114[3]` (acceleration), `pad_120[0x10]`.
- Existing field comment to change (not done): `unk_20` "sound emitter: countdown to the next
  repeat" is a generic per-object timer (`Obj_TickTimer`, 14 callers).
- Added to other headers: `tu_19450.h` `extern f32 gDeltaTime`; `tu_0A450.h`
  `extern Object *gCamera` (camera object; atlas tu = tu_0A450) and `extern f32 gProjScale`
  (projection scale; atlas tu blank, placed with its neighbour); new `tu_304C0.h` with
  `f32 Vec3_Distance(f32 *a, f32 *b)`.

## Toolchain / matching notes

- `ipow`'s empty 8-byte frame comes from `s32 unused[1]` (`unused[2]` gives 0x10 here).
- `AngleApproach` matches only with the division as a separate statement (`diff /= steps;`).
- The dt helpers match with `dt` loaded once into a float local and three separate products.

## Identification pass

- `Obj_ApplyVelocityDt` = `Obj_ApplyVelocity` with `gDeltaTime` instead of frame ticks / 100
  (`Obj_ApplyVelocityDt` proposed). TU name proposed: `src/game/world/motion` (tentative).

## Naming pass (remaining placeholders)

- `Vec3_AimAngles` (`Vec3_AimAngles(from, to, delta, angles)`): sets `delta = to - from`,
  `angles = { -atan2s(dy, horizontal), atan2s(dx, dz), 0 }` (pitch, yaw, roll as s16 angles), returns
  `Vec3_Distance(from, to)`. Callers: `LightningBolt_Update` and `IceBeam_Update` (effects). Both
  aim the beam from its owner at the target's aim height: rotX/rotY from the angles, the z scale from the
  distance.
