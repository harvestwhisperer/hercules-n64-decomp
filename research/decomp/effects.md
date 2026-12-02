# `src/game/gfx/effects` (us 0x7A8B0-0x84A90, 66 functions)

## Summary

Visual effects: the player's attack effects (beams, glows, shock wave, column), the weather
(snow/rain) object, flame and spark sprites, water ripples and splashes, the particle generator
("pgen") with its particle manager ("ptmgr"), hit effects, and the ambient particle field
("amb"). All 66 functions are written in C: 62 match in all four versions, 4 are `NON_MATCHING`
(readable C, ROM asm in the `#else`). The full build matches in us, pal, p1999 and p2000.

Evidence:
- Strings: "Unknown pgen type(a):(%d)\n" (`ParticleGen_Create`), "Unknown pgen type(b):(%d)\n" and
  "Unknown ptmgr state:(%d)\n" (`ParticleGen_Update`), "Invalid amb type:%d\n" (`Ambient_Create`).
- Every creator builds an `Object` (`Obj_CreateModel(slot)` with a model slot, or `Obj_CreateGeneric`)
  and sets `unk_170` (pre-update) to its update in this TU; textures and models load under
  alloc tag 0xD (`SetAllocTag`, freed with `Resource_FreeTag(0xD)`), draws use
  `Obj_DrawModelAnimTex` (animated image list), `Obj_DrawModel`, `Obj_FollowPlayerNode` or the TU's own draw
  routines (`Weather_Draw` weather, `ParticleGen_Draw` pgen, `Ambient_Draw` ambient), which emit
  `gDPLoadTextureBlock` + `gSP1Quadrangle` camera-facing quads.
- Callers: the player state handler `tu_6BA50/Hercules_Spells` (special attacks with animations
  0x16D/0x16F, `LightningSpell_Create`, `IceSpell_Create`, `FireSpell_Create`; `EarthSpell_Create` →
  `Shockwave_Create`), the enemies and bosses (`ParticleGen_Create` has ~30 callers: ares, braxis,
  minotaur, mnem, harpy, thief, witch, serena, mojo, ...), `serena` (water floor: ripples and
  splashes `Ripple_Create`/`WadeRipple_Show`/`Splash_Create`), `mojo` (`WarpFx_Create`,
  `Fire_Create`), `level` (beams `LightningBolt_Create`/`Spell_AddObjects`), and
  `tu_0A450/Area_Enter` (area setup → `Ambient_InitArea`).

Data owned: `.data` `sWeatherWindAngle` (weather wind angle), `sAmbientKinds` (32-byte table of ambient
particle kinds), `sAmbientKind8Colors` (four RGBA colours for ambient kind 8; `sAmbientKind8Colors+0x1..87` are bytes
inside it), `sAmbientWindAngle` (area 9 ambient wind angle). `.bss` `sAmbientKind4Frames..sLightningBoltImages+0x4`: image
lists of the effect objects (see the per-function table) and the ambient frame lists; globals
`gCyclopsShockwaveImage`, `gSpellEffectCount` (count of live column/shock-wave/ring objects; also read by
`tu_272F0/Game_InitGlobals`), `gHitEffect` (current hit effect, read by tu_66C50, tu_0A450,
tu_6BA50).

### One object or several?

No internal TU boundary is supported:
- `.text`: no zero padding inside the range; only the "open" (16-aligned, no padding) starts
  listed in `research/tu/review/tu_7A8B0.txt`, and all but `FireSpell_Update`/`Splash_Update` fail
  the `.rodata` alignment test in us.
- `.rodata` runs continuously in function order. The 12 zero bytes `D_80006C84` (once taken for
  inter-object padding) are the `{0, 0, 0}` initializer of a local array in `WarpFx_Update`; the
  C emits them in place and the build matches.
- `.bss`: the statics of the ambient code (`sAmbientKind4Frames..84C`, `860..89C`, `8C8..8DC`) are
  interleaved with statics used by the player effects (`850`, `8A8..8C0`, `8E8/8EC`), the
  weather (`89C`) and `MayorGlow_Create` (`854`) — one object's `.bss`.
- Calls cross the whole range (ambient → weather `Weather_Create`, spark `HitSpark_Create`, pgen
  `ParticleGen_Create`, `CyclopsShockwave_Update`).

## Functions

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `LightningSpell_Create(caster)` | player effect object (type 0x58, `unk_170 = LightningSpell_Update`, draw `Obj_FollowPlayerNode`, `unk_AC = &gHercWeaponMtxLocal`); gathers targets into `gSpellTargets` (`Spell_FindEnemies` range 2400, then `Spell_AddObjects` range 10000), sounds 0x65/0x19 at the caster | `tu_6BA50/Hercules_Spells` (player state handler) | matching | — |
| `LightningSpell_Update(obj)` | its `unk_170`: state 0 waits for `unk_34`; 1 creates per target a beam (`LightningBolt_Create`), a pgen (type 2) and a `GlowDisc_Create` burst at the target, plus a glow (`SpellGlow_Create(0x50)`) and a pgen on itself, all listed in `gSpellEffects` (at most 15 + 2); 2 lasts while the player (`gPlayer`) plays animation 0x16D and its `unk_124` < 64; 3 ends every listed effect by type (0x47 destroy, 0x50 / 0x52 `unk_44` = 2 / 1, 0x56 `unk_68` = 3), clears `unk_78` of enemy types 0xF..0x40 targets, frees alloc tag 0xD after `unk_3C` frames | (update) | matching | — |
| `LightningBolt_Create(owner, target)` | beam object: loads model slot 0x6E (res 0x31F) and two images (`sLightningBoltImages[2]`, res 0x804/0x805) under alloc tag 0xD; type 0x50, draw `Obj_DrawModelAnimTex`; `unk_74`/`unk_78` = owner/target, `unk_7C` = aim height by target type (100/75/220/150/50) | `LightningSpell_Update`, `level/GosPedestal_Update`, `level/OlympusKey_Update` | matching (all four; `RES()`) | — |
| `LightningBolt_Update(obj)` | beam update: `Vec3_AimAngles` from owner to the target's aim point gives the angles (`unk_4`, `unk_8`) and length (`scale[2]` = dist / 750 * 256); random roll / width / frame delay every 16..35 frames; red tint pulses with `sinf(frame)`; state 2 destroys | (update) | matching | — |
| `SpellGlow_Create(kind)` | glow object at `gPlayerNodePos` (type 0x52, slot 0x71, res 0x7CB; image 0x6BC for kind 0x50 else 0x885 in `gSpellGlowImage`); alpha 0x80/0x50 | `LightningSpell_Update`, `IceSpell_Update` | matching: the image as two `Resource_Load` calls and the alpha stored in both arms of an if/else | — |
| `SpellGlow_Update(obj)` | glow update: follows `gPlayerNodePos`; kind 0x50 pulses red; state 1 destroys | (update) | matching | — |
| `Spell_FindEnemies(self, range, angle, arg3)` | clears `gSpellTargets[5]` and fills it with live enemies (type 0xE..0x1E or 0x40, `unk_B4` > 0, `unk_4C.h[1]` < 2 unless 0x40, `unk_170` not `Warrior_WaitDialog`) with `Obj_Distance` < range and `Obj_InView(self, obj, angle, arg3)`; returns the count | `LightningSpell_Create`, `IceSpell_Create` | matching (the limit 2 is a variable: `slti` on an `lhu`) | — |
| `Spell_AddObjects(self, range, angle, arg3, count)` | appends type 3 / 0x48 objects to `gSpellTargets` after `count` | `LightningSpell_Create`, `level/GosPedestal_Update`, `level/OlympusKey_Update` | matching | — |
| `FireSpellRing_Create(tint)` | spinning ring on the player (type 0x51, slot 0x6F, image `sFireSpellRingImage`), `unk_7C` = object whose alpha it copies | `FireSpell_Create` | matching | — |
| `FireSpellRing_Update(obj)` | ring update: follows the player, `unk_8 -= 0x600`, copies the tint object's alpha to alpha and RGB; after 100 frames destroys itself and drops `gSpellEffectCount` (frees tag 0xD at 0) | (update) | matching | — |
| `IceSpell_Create(caster)` | second player effect object (type 0x58, `unk_170 = IceSpell_Update`), sound 0x8E, targets from `Spell_FindEnemies` (2400) | `tu_6BA50/Hercules_Spells` | matching | — |
| `IceSpell_Update(obj)` | its `unk_170`: per target a beam (`IceBeam_Create`), a pgen (type 10) and a `IceBlock_Create` object (counted in `unk_44`); a glow `SpellGlow_Create(0x4F)` and a pgen on itself; state 2 while the player plays animation 0x16F and `unk_124` < 95; state 3 ends them (0x52/0x4F/0x56/0x5D) and destroys itself when `unk_44` reaches 0 and `unk_3C` runs out | (update) | matches: chained `effect = gSpellEffects[count++] = ...`, cases in the lightning order, glow/pgen in `do { } while (0)` | — |
| `IceBlock_Create(target, owner)` | object on the target (type 0x5D, slot 0x72, res 0x4EE), random heading, fade-in step 8, `unk_54` = 140 | `IceSpell_Update` | matching (`RES()`) | — |
| `IceBlock_Update(obj)` | state 1 follows the target and raises alpha (max 254), setting the target's `unk_28` to min(alpha, 170); state 2 counts `unk_54` down, then (sound 0x8D, owner `unk_DC` = 9 if set) decrements the owner's `unk_44`, clears the target's `unk_78`, destroys itself; sets the player's `unk_20` = 15 every frame | (update) | matching | — |
| `IceBeam_Create(owner, target)` | beam like `LightningBolt_Create` (type 0x4F, slot 0x6D, res 0x4EF, image `sIceBeamImage[1]` res 0x4ED) | `IceSpell_Update` | matching (`RES()`; `sIceBeamImage` is an array: its address stays in `$s1`) | — |
| `IceBeam_Update(obj)` | its update, like `LightningBolt_Update` without the random roll | (update) | matching | — |
| `Shockwave_Create(caster)` | shock wave (type 0x4E, slot 0x6B, res 0x31C, image `sShockwaveImage` res 0x31D) 50 above the caster with a sound emitter (fx 0x15) in `unk_190`; counted in `gSpellEffectCount` | `tu_6BA50/EarthSpell_Create` | matching (`RES()`) | — |
| `Shockwave_Update(obj)` | shock-wave update: grows x by 5.2, y by 2, `ScreenShake(10)`, alpha falls with size; at size `unk_3C` destroys itself and its emitter | (update) | matching | — |
| `CyclopsShockwave_Update(obj)` | the same without the screen shake and `gSpellEffectCount` | `CyclopsShockwave_Create` | matching | — |
| `FireSpell_Create(caster)` | column (type 0x4D, slot 0x6A, res 0x3A2, five images `sFireSpellImages[5]` 0x406..0x40A) at the caster, plus the ring (`FireSpellRing_Create`, slot 0x6F res 0x5DA, image `sFireSpellRingImage` res 0x3A3), sound 0x18 | `tu_6BA50/Hercules_Spells` | matching (`RES()`) | — |
| `FireSpell_Update(obj)` | column update: widens by 3 until `unk_3C`, holds 50 frames, shrinks height by 2 to `unk_50`, then destroys itself and frees tag 0xD when `gSpellEffectCount` reaches 0; spins `unk_8 += 0x500` | (update) | matching | — |
| `Weather_Create(state, vel, kind, intensity)` | creates the weather object (type 0x53): snow (kind 0) or rain streaks (kind 1), its drift, a 15x15 grid of cells (`sWeatherCells`) around the camera with random heights, a double-buffered vertex buffer | `Ambient_InitArea` | NON_MATCHING: store scheduling after the object is created (the creator issue) | — |
| `Weather_SetState(state, vel)` | sets the weather state `gWeatherState` and drift `gWeatherDrift` | `Weather_Update` | matching | — |
| `Weather_Update(obj)` | weather update: rotating wind in areas 8/9, intensity fades toward the sector's `gSectorWeather` | (update) | matching | — |
| `Weather_Draw(obj)` | weather draw: one textured quad per visible cell, cells wrap around the camera; returns 1 | (draw) | NON_MATCHING: register allocation | — |
| `WarpFx_CreateLayer(pos, slot)` | creates one model layer object (slots 0x73..0x76) at pos | `WarpFx_Create`, `level` | matching (`RES()`) | — |
| `WarpFx_Create(pos)` | creates the four layers | `mojo` | matching | — |
| `WarpFx_Update(obj)` | layer update: faces the camera, pulses alpha, rotates the model's texture coordinates | (update) | matching | — |
| `Sprite_DrawGlow(obj)` | draw: sprite plus orange glow (`Draw3DSpriteTex32x32x32Max`, `DrawGourBall`) | (draw) | matching | — |
| `Fire_Create(x, y, z, w, h, arg5, arg6, big)` | flame sprite object (type 0x3E) | `mojo` | matching (the scale/hurt-zone tail repeated in both arms of `if (big)`) | — |
| `Spark_Update(obj)` | animates (`Sprite_Animate`) and grows a sprite | (update) | matching | — |
| `Spark_Draw(obj)` | draw: sprite plus pale glow | (draw) | matching | — |
| `Spark_Create(x, y, z)` | growing sprite, icon frames 0x509..0x510; returns the object | ares, minotaur, tu_4A0E0, tu_66C50, tu_6BA50 | matching (`RES()`, `ICON()`) | — |
| `HitSpark_Create(x, y, z)` | growing spark sprite, icon frames 0x4B9..0x4BC | `HitEffect_Create` | matching (`RES()`, `ICON()`) | — |
| `Ripple_Create(obj, color)` | water ripple ring | tu_304C0, tu_66C50, tu_6BA50, tu_72FD0, tu_84A90 | matching (`RES()`, `ICON()`) | — |
| `WadeRipple_Hide()` | hides the wading ripple `gWadeRipple` | tu_66C50, tu_6BA50, tu_72FD0 | matching | — |
| `WadeRipple_Show(obj, color)` | persistent wading ripple (`gWadeRipple`) | tu_66C50, tu_6BA50, tu_72FD0 | matching (`RES()`, `ICON()`) | — |
| `Splash_Update(obj)` | splash update | (update) | matching | — |
| `Splash_Create(obj, color, high)` | water splash | tu_304C0, tu_66C50, tu_6BA50, tu_72FD0 | NON_MATCHING: allocation of the constant 1 in the final stores | — |
| `Ripple_Update(obj)` | ripple update | (update) | matching | — |
| `Sprite_Animate(obj)` | sprite frame animator over `gIconTable` | `Fire_Create`, `Spark_Update`, `WadeRipple_Show`, `Splash_Update`, tu_0A450 | matching | — |
| `ParticleGen_Create(type, pos, rot, ...)` | particle generator ("pgen", type 0x56, `unk_170 = ParticleGen_Update`, priority 8): copies pos (3 floats) and rot (3 ints), keeps its parameters in `unk_2C..unk_50`, loads 1-2 textures by type into `unk_80`/`unk_84`; unknown types → "Unknown pgen type(a)" | ~30 (see summary) | matching (`RES()`) | `ParticleGen_Create` (tentative) |
| `ParticleGen_Update(obj)` | its state machine ("ptmgr"): 0 allocates `unk_2C` × 0x44-byte particles (`unk_74`) and × 0x80 bytes of Vtx (`unk_78`), 1/3 run the updater of the type, 2 waits `unk_60` frames, frees both and destroys the object | (pre-update) | NON_MATCHING: `$s1`/`$s2` swapped | `ParticleGen_Update` (tentative) |
| `ParticleGen_UpdateRise(obj)` | type 0x4E: rising particles with random drift, masked colour channels fade with height | `ParticleGen_Update` | NON_MATCHING: scheduling in the position update | — |
| `ParticleGen_UpdateBounce(obj)` | type 0x4D: thrown particles under gravity, bounce losing 1/4 of their speed | `ParticleGen_Update` | matching | — |
| `ParticleGen_UpdateRing(obj)` | type 1: ring circling at radius `unk_38`, rising, growing, fading | `ParticleGen_Update` | matching | — |
| `ParticleGen_UpdateSmoke(obj)` | types 0x4B/0x4C: smoke along the heading, rises, spins, grows, fades | `ParticleGen_Update` | NON_MATCHING: only a `modern-asn64` hazard-nop difference (see toolchain) | — |
| `ParticleGen_UpdateDust(obj)` | type 3: one dust particle per frame with a shared fading alpha (`unk_44`); returns 2 when done | `ParticleGen_Update` | NON_MATCHING: `$s6`/`$s7` swapped | — |
| `ParticleGen_UpdateSparks(obj)` | type 4: falling, spinning sparks; with `unk_50` returns 2 after the last of `unk_2C` dies | `ParticleGen_Update` | matching | — |
| `ParticleGen_UpdateOwnerBurst(obj)` | types 2/10/12: burst at the owner (`unk_38` an object, -999 a fixed spot, 0 `gPlayerNodePos`), fades over `unk_50` frames | `ParticleGen_Update` | matching | — |
| `ParticleGen_UpdateShots(obj)` | types 7/8: boss shots from the owner (from node `*unk_4C` via `Obj_GetMtxWorldPos` for types 6/9) at the target; hitting the player within 100 (200 when `gBoss->unk_10 == 9`) calls `Obj_TakeDamage`, then per character `Hercules_TakeHit` / `Iolaus_TakeHit` / `Serena_TakeHit`; near a type 18 target turns into a spinning burst; `gPlayerInvulnTimer` disables the damage | `ParticleGen_Update` | NON_MATCHING: stack slots of three locals, one float register | — |
| `ParticleGen_UpdateBurst(obj)` | types 5/6/11: burst at the generator, fades over `unk_38` frames; returns 2 when none is alive | `ParticleGen_Update` | matching | — |
| `ParticleGen_Draw(obj)` | pgen draw: per live particle a view-space cull, RGBA16/32 texture load, 4 Vtx rolled by `Mtx3_RotateZ`, `gSP1Quadrangle(0, 3, 2, 1)` | (draw) | NON_MATCHING: register allocation | `ParticleGen_Draw` (tentative) |
| `HitEffect_Create(obj, target)` | melee hit effect: rumble, hit sound by target type, then a spark burst (`HitSpark_Create`) or pgen type 0xB, kept in `gHitEffect` (one at a time) | tu_304C0, tu_66C50, tu_6BA50 | matching | — |
| `GlowDisc_Destroy(obj)` | destroy of the `GlowDisc_Create` object: frees `unk_78`, `Obj_Free` | (destroy) | matching | — |
| `GlowDisc_Create(pos, color, count, scale)` | type 0x47 object drawn by `Obj_DrawDisc`: colour (default white), scale, zeroed buffer of (count + 1) × 32 bytes | `LightningSpell_Update`, braxis, level, npc, tu_46700 | matching | — |
| `Ambient_Create(mode, kinds, grid)` | ambient particle field (type 0x5C): grid × grid 0x44-byte particles (`AmbientParticle`) in a 0x860 × 800 box; kinds 1/2/4/8/0x10 drawn from `sAmbientKinds` under the `kinds` mask, each with its texture frames in `.bss` and a random mover; waits on `osPiGetStatus` first; unknown kind → "Invalid amb type" | `Ambient_InitArea` | matching (`RES()`, PAL only) | `Ambient_Create` (tentative) |
| `Ambient_SetMode(mode, vel)` | sets the ambient fade mode `gAmbientMode` (4 = keep) and drift `gAmbientDrift` | `Ambient_Update` | matching | — |
| `Ambient_Update(obj)` | ambient pre-update: area 9 wind (`sAmbientWindAngle`), fade by mode, each particle's update, switches `update` between `Obj_NoOp` and the draw | (pre-update) | matching | `Ambient_Update` (tentative) |
| `AmbientParticle_Drift(p)` | mover: drift at a random speed | `Ambient_Update` | matching | — |
| `AmbientParticle_Circle(p)` | mover: sinusoidal circling | `Ambient_Update` | matching | — |
| `AmbientParticle_Fall(p)` | mover: falling and swaying (leaves); adds both the sin and cos terms to `pos[0]` (pos[2] probably meant) | `Ambient_Update` | matches: `dir` reused for the integer phase, `amp` local before the `sinf` call, `sway` in two statements | — |
| `Ambient_Draw(obj)` | ambient draw: `G_RM_XLU_SURF`, textures cached by (frame, kind), camera-space quads wrapping around the camera; returns 1 | (draw) | NON_MATCHING: register allocation and scheduling | `Ambient_Draw` (tentative) |
| `MayorGlow_Create(slot)` | model object type 0x51 (model 0x5DA, image 0x3A3 in `sMayorGlowImages`) | npc | matching (`RES()`) | — |
| `CyclopsShockwave_Create(slot)` | model object type 0x4E, pre-update `CyclopsShockwave_Update`, sound emitter 0x15, image `gCyclopsShockwaveImage` (loaded by `Mojo_LoadLevel`) | tu_4A0E0 | matching | — |
| `Ambient_InitArea(area)` | per-area ambient start: areas 8/9 weather (`Weather_Create`), others `Ambient_Create(1, kinds, grid)` | `tu_0A450/Area_Enter` | matching | `Ambient_InitArea` (tentative) |

## Version differences (lines for `docs/version_diffs.md`)

- PAL loads different resource IDs (its archive is numbered differently, mostly 0x1E..0x20 lower)
  in `LightningBolt_Create`, `SpellGlow_Create`, `IceBlock_Create`, `IceBeam_Create`, `Shockwave_Create`,
  `FireSpell_Create`, `Weather_Create`, `WarpFx_CreateLayer`, `Fire_Create`, `Spark_Create`,
  `HitSpark_Create`, `Ripple_Create`, `WadeRipple_Show`, `Splash_Create`, `ParticleGen_Create`,
  `Ambient_Create`, `MayorGlow_Create` (`RES(us, pal)`); p1999/p2000 lower IDs ≥ 2006 by 2
  (`LightningBolt_Create`, `SpellGlow_Create`, `WarpFx_CreateLayer`, `Ripple_Create`, `WadeRipple_Show`, as listed).
- PAL: the `gIconTable` slots used by `Fire_Create`, `Spark_Create`, `HitSpark_Create`,
  `Ripple_Create`, `WadeRipple_Show`, `Splash_Create` are 2 higher (`ICON(us)`).
- `docs/version_diffs.md`'s summary list for p1999/p2000 is complete for this TU; the PAL-only
  immediates of `Ambient_Create` and `MayorGlow_Create` are not mentioned there yet.

## Types

- `Particle` (0x44): particle of a pgen (`include/types/effects.h`).
- `AmbientParticle` (0x44): ambient particle (`include/types/effects.h`). A different layout from
  `Particle` (it has an update pointer at 0x2C and frame list at 0x30; the pgen particle has
  accel + vel there).

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `ParticleGen_Create` | `ParticleGen_Create` | tentative | "Unknown pgen type(a)" in it; creates the generator object |
| `ParticleGen_Update` | `ParticleGen_Update` | tentative | "Unknown pgen type(b)", "Unknown ptmgr state" |
| `ParticleGen_Draw` | `ParticleGen_Draw` | tentative | draws the pgen particles |
| `Ambient_Create` | `Ambient_Create` | tentative | "Invalid amb type:%d" |
| `Ambient_Update` | `Ambient_Update` | tentative | pre-update of the `Ambient_Create` object |
| `Ambient_Draw` | `Ambient_Draw` | tentative | draw of the `Ambient_Create` object |
| `Ambient_InitArea` | `Ambient_InitArea` | tentative | per-area start of weather / ambient particles |

The TU itself has no name evidence (`effects`/`fx` would be descriptive only).

## Proposed atlas changes

- Sizes: `gSpellTargets` 0x14 (`Object *[5]`, effect targets), `sLightningBoltImages` 0x8 (`s32[2]`, so
  `sLightningBoltImages+0x4` is its element 1, not a symbol), `sFireSpellImages` 0x14 (`s32[5]`), `sIceBeamImage`,
  `sShockwaveImage`, `sMayorGlowImages` `s32[1]` (their addresses stay in saved registers), the ambient
  frame lists `sAmbientKind4Frames[4]`, `sAmbientKind8Frames[4]`, `sAmbientKind10Frames[4]`, `sAmbientKind1Frames[5]`,
  `sAmbientKind2Frames[6]`; `sAmbientKinds` 0x20 (`u8[32]`), `sAmbientKind8Colors` 0x10 (`u8[16]`; `sAmbientKind8Colors+0x1..87` are
  bytes inside it).
- `gIconTable+0x3A4`, `gIconTable+0x3C4`, `gIconTable+0x3D4`, `gIconTable+0x3F4`, `gIconTable+0x414`, `gIconTable+0x434`,
  `gIconTable+0x438` are `gIconTable[0xE9]`, `[0xF1]`, `[0xF5]`, `[0xFD]`, `[0x105]`, `[0x10D]`,
  `[0x10E]` (PAL index + 2); the C indexes `gIconTable` instead.
- Notes: `gSectorWeather` weather intensity of the sector, `gWeatherState` weather state (0 off,
  1 steady, 2 changing), `gWeatherDrift` weather drift (`f32[3]`), `sWeatherCells` weather cell grid,
  `gWadeRipple` wading-ripple object, `gAmbientMode` ambient fade mode, `gAmbientDrift` ambient drift
  (`f32[3]`), `gPlayerInvulnTimer` flag that blocks pgen type 7/8 shot damage, `gSpellEffectCount` live effect
  count, `gHitEffect` current hit effect, `gCyclopsShockwaveImage` image of the `CyclopsShockwave_Create` object (also
  declared locally in `mojo.c`; could move to `tu_7A8B0.h`).
- `ParticleGen_Create`'s parameters: arg1 is an `f32 *` position, arg2 an `s32 *` rotation, owner /
  target are objects only for types 2/7/8 (ints otherwise). Changing the prototype means updating
  the `(s32)` casts in its callers (thief, witch, serena, ares, braxis, mojo, tu_56610, minotaur,
  harpy, mnem, tu_54760, ...); not done.

## Toolchain / matching notes

- `modern-asn64.py`: when `mfhi`/`mflo` is followed within two instructions by `mul.s` and then
  `mult`, it inserts both the HI/LO hazard nop and the `mul.s`→`mult` nop; the real asn64 lets
  one nop serve both (ROM `mfhi; mul.s; nop; mult`). This is the only difference left in
  `ParticleGen_UpdateSmoke`. Fix belongs in the `mult` branch (skip the `prev_mul` nop right after hazard
  nops); not changed here.
- A global image list whose address stays in a saved register is an array (`sIceBeamImage[1]`).
- `lhu` + `slti` (not `sltiu`) on a `u16` field: the limit was a variable (`Spell_FindEnemies`).
- `gSpellEffects[count++] = ...` repeated (strength-reduced to a pointer) reproduces the ROM's
  effect lists; a local pointer `p++` does not.
- `switch` case order decides the order of the case bodies and the constants' registers
  (`LightningSpell_Update`).
- Particle loops are `for (i...) { p = &particles[i]; ... }`; position updates in x, y, z order
  after the velocity update; `if ((x == 0) & (done != 0))` gives `sltiu`/`and`.
- Statement placement ahead of a run of stores (loads before stores in the ROM) fixed several
  creators.

## Identification pass

Spells: `Hercules_Spells` (hercules) spends one of `gItems[59..62]` per C button; the pickup
messages in `tu_304C0/Pickup_Contact` name them (`0x59` "Earth Potion" → `gItems[59]`, `0x5A` "Fire
Potion" → 60, `0x5B` "Lightning Potion" → 61, `0x5C` "Ice Potion" → 62). So:
- Lightning (61): `LightningSpell_Create`/`LightningSpell_Update` (spell object), `LightningBolt_Create`/`LightningBolt_Update`
  (bolt to each target), glow `SpellGlow_Create` kind 0x50.
- Ice (62): `IceSpell_Create`/`IceSpell_Update`, beams `IceBeam_Create`/`IceBeam_Update`, and
  `IceBlock_Create`/`IceBlock_Update` on each target (model 0x4EE, texture `ice2`: an ice block).
- Fire (60): `FireSpell_Create`/`FireSpell_Update` (model 0x3A2, texture `fyring1bit`) plus the ring
  `FireSpellRing_Create`/`FireSpellRing_Update`.
- Earth (59): `hercules/EarthSpell_Create` (falling rocks) creates the shock wave `Shockwave_Create`.
- `CyclopsShockwave_Create` + `CyclopsShockwave_Update`: the Cyclops's shock wave when it gets up (slot 0x6C = 0x31C
  and `gCyclopsShockwaveImage` = 0x31D are loaded by the Cyclops actor type).

Globals (atlas notes/sizes set): `gSpellTargets` `Object *[5]` spell targets, `gSpellTargetCount` their
count, `gSpellEffects` `Object *[15]` spell effects (the lightning spell with five targets writes 17
entries, two past the end into `gUseReflectLookAt`/`gMnemAimTarget`), `gSpellGlowImage` glow image,
`gWadeRipple` wading ripple, `gWeatherState`/`gWeatherDrift`/`gSectorWeather`/`sWeatherWindAngle`/`sWeatherCells`
weather state/drift/sector intensity/wind/cells, `gAmbientMode`/`gAmbientDrift`/`sAmbientWindAngle`/
`sAmbientParticles`/`sAmbientKinds`/`sAmbientKind8Colors` ambient mode/drift/wind/particles/kinds/colours, the
image lists `sAmbientKind4Frames..sLightningBoltImages+0x4` (inner labels noted as elements).

`ParticleGen_Create` now takes `f32 *pos, s32 *rot, s32 count` (callers lost their `(s32)` casts).
`Particle` → `Particle`, `AmbientParticle` → `AmbientParticle` proposed; their `scaleX/Y`,
`spin`, `orbitAngle` fields named from the updaters; `unk_3E` (per-type roll/bounce/growth) and the
ambient `unk_3C..unk_42` (per-mover scratch) stay unnamed.

## Object views (`include/types/vars_effect.h`)

The object words 0x2C..0x9F of every effect type are named by a view in `ObjectVars`; the
function table above still quotes the old `unk_XX` offsets. Evidence per word is in the comments
of the header and in the phase-1 tables (creators, updates and draw callbacks of each type).

| View | Objects (creator) |
|---|---|
| `sprite` | sprites of `Draw3DSpriteTex32x32x32Max` / `Sprite_Animate`: `Spark_Create`, `HitSpark_Create`, `Ripple_Create`, `WadeRipple_Show`, `Splash_Create` (`hitAnim` 0x90 is the same word as in `pgen`: `gHitEffect` is either) |
| `fire` | `Fire_Create` (sprite words plus the `Fire_Contact` damage zone) |
| `animTex` | models of `Obj_DrawModelAnimTex` (`MayorGlow_Create`); its per-type views repeat its names: `beam` (`LightningBolt_Create`, `IceBeam_Create`), `spellGlow`, `fireSpellRing`, `shockwave` (`Shockwave_Create`, `CyclopsShockwave_Create`), `fireSpell` |
| `spell` | `LightningSpell_Create`, `IceSpell_Create` (`ready` set by `Obj_FollowPlayerNode`) |
| `iceBlock`, `weather`, `ambient` | `IceBlock_Create`, `Weather_Create`, `Ambient_Create` |
| `texTurn` | `WarpFx_CreateLayer` layers |
| `disc` | `GlowDisc_Create` (drawn by `Obj_DrawDisc`) |
| `pgen` | `ParticleGen_Create`: words 0x38..0x50 are the union `cfg` with one member per updater (`rise`, `bounce`, `ring`, `smoke`, `dust`, `sparks`, `ownerBurst`, `shots`, `burst`) and `args` for the create call; 0x34 is `spawn.interval`, or `spawn.dustCount` for type 3 |

Enemies hit by a spell use the shared `actor` view (`spellStun`, `hold`). `HitEffect_Create`
reads a type 0x20 object's 0x30 as `vars.throwable.kind`.

## Naming pass (remaining placeholders)

- `WarpFx_CreateLayer`: loads model slot `slot` (0x73..0x76, resources
  0x870..0x873 us) and creates a type-0x54 model object 200 above `pos` with update
  `WarpFx_Update` and a per-layer alpha pulse (8, 0, 11, -6). Callers: `WarpFx_Create` and five
  places in `level` (`GosWarp_Update` and the other script warps), which store the four layers in
  `vars.warp.effects[0..3]` of a warp object before running `Warp_Update`.
- `WarpFx_Create`: the four layers at `pos`. Caller: `Mojo_LoadLevel`, for a
  WARP object (template type 0x4C) that is none of the named Olympus/GoS warps and has `p[2] != 0`.
- `WarpFx_Update`: update of the layers (`TexTurnVars`): faces the camera, pulses
  alpha, turns the model's texture coordinates by `texTurn` once per frame. Set only by
  `WarpFx_CreateLayer`.
- `Sprite_DrawGlow`: `Draw3DSpriteTex32x32x32Max` plus an orange (0xFF, 0x10, 0)
  `DrawGourBall` of 6 segments. Unreferenced in all four versions (no `jal`, no `%hi/%lo`, no
  pointer word in the ROM). Same shape as `Spark_Draw` (blue glow), and like `Spark_Draw` it sits
  just before its object's creator, here `Fire_Create`, whose objects draw with plain
  `Draw3DSpriteTex32x32x32Max`: possibly a flame draw that was replaced, but nothing ties it to
  fire, so the name says only what it draws.
- `GlowDisc_Destroy`: `destroy` of the `GlowDisc_Create` object: frees
  `vars.disc.vtxBuf`, `Obj_Free`.
- `GlowDisc_Create`: type-0x47 object drawn by `Obj_DrawDisc` (`DiscVars`, a fan
  fading from the centre colour to black), colour (default white), scale, `count` segments, vertex
  buffer `(count + 1) * 32` bytes. Callers: `LightningSpell_Update` (bursts at targets), `level`
  (glows on models, `glow` locals), `Mayor_Create` (`vars.npc.light`), `braxis`, `mnem`.
- `MayorGlow_Create`: loads model 0x5DA (the fire-spell ring model) in `slot` and
  image 0x3A3 into `sMayorGlowImages`, creates a type-0x51 `Obj_DrawModelAnimTex` object tinted
  (0x39, 0x7B, 0xC6), scrolling texture, scale 20, no update. Only caller: `Mayor_Create` (slot
  0x70), stored as `vars.npc.glow` while `gDialogVars.mayorGem == 0`; `Npc_Update` fades it out.
