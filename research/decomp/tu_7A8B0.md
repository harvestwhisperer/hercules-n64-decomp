# `src/game/tu_7A8B0` (us 0x7A8B0-0x84A90, 66 functions)

## Summary

Visual effects: the player's attack effects (beams, glows, shock wave, column), the weather
(snow/rain) object, flame and spark sprites, water ripples and splashes, the particle generator
("pgen") with its particle manager ("ptmgr"), hit effects, and the ambient particle field
("amb"). All 66 functions are written in C: 52 match in all four versions, 14 are `NON_MATCHING`
(readable C, ROM asm in the `#else`). The full build matches in us, pal, p1999 and p2000.

Evidence:
- Strings: "Unknown pgen type(a):(%d)\n" (`ParticleGen_Create`), "Unknown pgen type(b):(%d)\n" and
  "Unknown ptmgr state:(%d)\n" (`ParticleGen_Update`), "Invalid amb type:%d\n" (`Ambient_Create`).
- Every creator builds an `Object` (`func_80026748(slot)` with a model slot, or `func_800267EC`)
  and sets `unk_170` (pre-update) to its update in this TU; textures and models load under
  alloc tag 0xD (`SetAllocTag`, freed with `Resource_FreeTag(0xD)`), draws use
  `func_80013090` (animated image list), `func_80012AB8`, `func_80012CE0` or the TU's own draw
  routines (`func_8007C344` weather, `ParticleGen_Draw` pgen, `Ambient_Draw` ambient), which emit
  `gDPLoadTextureBlock` + `gSP1Quadrangle` camera-facing quads.
- Callers: the player state handler `tu_6BA50/Hercules_Spells` (special attacks with animations
  0x16D/0x16F, `func_80079CB0`, `func_8007ABB8`, `func_8007B848`; `func_8007059C` →
  `func_8007B4B8`), the enemies and bosses (`ParticleGen_Create` has ~30 callers: ares, braxis,
  minotaur, mnem, harpy, thief, witch, serena, mojo, ...), `serena` (water floor: ripples and
  splashes `func_8007DA5C`/`func_8007DBE4`/`func_8007DF00`), `mojo` (`func_8007CFC8`,
  `func_8007D2B8`), `level` (beams `func_8007A19C`/`func_8007A8AC`), and
  `tu_0A450/Area_Enter` (area setup → `Ambient_InitArea`).

Data owned: `.data` `D_800B8160` (weather wind angle), `D_800B8164` (32-byte table of ambient
particle kinds), `D_800B8184` (four RGBA colours for ambient kind 8; `D_800B8185..87` are bytes
inside it), `D_800B8194` (area 9 ambient wind angle). `.bss` `D_8017A840..D_8017A8EC`: image
lists of the effect objects (see the per-function table) and the ambient frame lists; globals
`D_8017A858`, `D_8017A8A0` (count of live column/shock-wave/ring objects; also read by
`tu_272F0/func_800269B8`), `D_8017A8E0` (current hit effect, read by tu_66C50, tu_0A450,
tu_6BA50).

### One object or several?

No internal TU boundary is supported:
- `.text`: no zero padding inside the range; only the "open" (16-aligned, no padding) starts
  listed in `research/tu/review/tu_7A8B0.txt`, and all but `func_8007BAD0`/`func_8007DE30` fail
  the `.rodata` alignment test in us.
- `.rodata` runs continuously in function order. The 12 zero bytes `D_80006C84` (once taken for
  inter-object padding) are the `{0, 0, 0}` initializer of a local array in `func_8007D018`; the
  C emits them in place and the build matches.
- `.bss`: the statics of the ambient code (`D_8017A840..84C`, `860..89C`, `8C8..8DC`) are
  interleaved with statics used by the player effects (`850`, `8A8..8C0`, `8E8/8EC`), the
  weather (`89C`) and `func_80083B1C` (`854`) — one object's `.bss`.
- Calls cross the whole range (ambient → weather `func_8007BC94`, spark `func_8007D8E0`, pgen
  `ParticleGen_Create`, `func_8007B798`).

## Functions

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `func_80079CB0(caster)` | player effect object (type 0x58, `unk_170 = func_80079DC8`, draw `func_80012CE0`, `unk_AC = &D_800BCD04`); gathers targets into `D_800BCC60` (`func_8007A740` range 2400, then `func_8007A8AC` range 10000), sounds 0x65/0x19 at the caster | `tu_6BA50/Hercules_Spells` (player state handler) | matching | — |
| `func_80079DC8(obj)` | its `unk_170`: state 0 waits for `unk_34`; 1 creates per target a beam (`func_8007A19C`), a pgen (type 2) and a `func_80081F48` burst at the target, plus a glow (`func_8007A510(0x50)`) and a pgen on itself, all listed in `D_800BDE60` (at most 15 + 2); 2 lasts while the player (`D_800BD2D0`) plays animation 0x16D and its `unk_124` < 64; 3 ends every listed effect by type (0x47 destroy, 0x50 / 0x52 `unk_44` = 2 / 1, 0x56 `unk_68` = 3), clears `unk_78` of enemy types 0xF..0x40 targets, frees alloc tag 0xD after `unk_3C` frames | (update) | matching | — |
| `func_8007A19C(owner, target)` | beam object: loads model slot 0x6E (res 0x31F) and two images (`D_8017A8E8[2]`, res 0x804/0x805) under alloc tag 0xD; type 0x50, draw `func_80013090`; `unk_74`/`unk_78` = owner/target, `unk_7C` = aim height by target type (100/75/220/150/50) | `func_80079DC8`, `level/func_80038BC8`, `level/func_800397A4` | matching (all four; `RES()`) | — |
| `func_8007A36C(obj)` | beam update: `func_80025C50` from owner to the target's aim point gives the angles (`unk_4`, `unk_8`) and length (`scale[2]` = dist / 750 * 256); random roll / width / frame delay every 16..35 frames; red tint pulses with `sinf(frame)`; state 2 destroys | (update) | matching | — |
| `func_8007A510(kind)` | glow object at `D_800BD358` (type 0x52, slot 0x71, res 0x7CB; image 0x6BC for kind 0x50 else 0x885 in `D_800BDA90`); alpha 0x80/0x50 | `func_80079DC8`, `func_8007AC8C` | NON_MATCHING: constant 1 kept in `$s2` (all versions identical otherwise) | — |
| `func_8007A668(obj)` | glow update: follows `D_800BD358`; kind 0x50 pulses red; state 1 destroys | (update) | matching | — |
| `func_8007A740(self, range, angle, arg3)` | clears `D_800BCC60[5]` and fills it with live enemies (type 0xE..0x1E or 0x40, `unk_B4` > 0, `unk_4C.h[1]` < 2 unless 0x40, `unk_170` not `func_8004F9DC`) with `Obj_Distance` < range and `Obj_InView(self, obj, angle, arg3)`; returns the count | `func_80079CB0`, `func_8007ABB8` | matching (the limit 2 is a variable: `slti` on an `lhu`) | — |
| `func_8007A8AC(self, range, angle, arg3, count)` | appends type 3 / 0x48 objects to `D_800BCC60` after `count` | `func_80079CB0`, `level/func_80038BC8`, `level/func_800397A4` | matching | — |
| `func_8007A9BC(tint)` | spinning ring on the player (type 0x51, slot 0x6F, image `D_8017A850`), `unk_7C` = object whose alpha it copies | `func_8007B848` | matching | — |
| `func_8007AB04(obj)` | ring update: follows the player, `unk_8 -= 0x600`, copies the tint object's alpha to alpha and RGB; after 100 frames destroys itself and drops `D_8017A8A0` (frees tag 0xD at 0) | (update) | matching | — |
| `func_8007ABB8(caster)` | second player effect object (type 0x58, `unk_170 = func_8007AC8C`), sound 0x8E, targets from `func_8007A740` (2400) | `tu_6BA50/Hercules_Spells` | matching | — |
| `func_8007AC8C(obj)` | its `unk_170`: per target a beam (`func_8007B208`), a pgen (type 10) and a `func_8007AFA8` object (counted in `unk_44`); a glow `func_8007A510(0x4F)` and a pgen on itself; state 2 while the player plays animation 0x16F and `unk_124` < 95; state 3 ends them (0x52/0x4F/0x56/0x5D) and destroys itself when `unk_44` reaches 0 and `unk_3C` runs out | (update) | NON_MATCHING: `count`/`i` saved registers swapped | — |
| `func_8007AFA8(target, owner)` | object on the target (type 0x5D, slot 0x72, res 0x4EE), random heading, fade-in step 8, `unk_54` = 140 | `func_8007AC8C` | matching (`RES()`) | — |
| `func_8007B0CC(obj)` | state 1 follows the target and raises alpha (max 254), setting the target's `unk_28` to min(alpha, 170); state 2 counts `unk_54` down, then (sound 0x8D, owner `unk_DC` = 9 if set) decrements the owner's `unk_44`, clears the target's `unk_78`, destroys itself; sets the player's `unk_20` = 15 every frame | (update) | matching | — |
| `func_8007B208(owner, target)` | beam like `func_8007A19C` (type 0x4F, slot 0x6D, res 0x4EF, image `D_8017A8C0[1]` res 0x4ED) | `func_8007AC8C` | matching (`RES()`; `D_8017A8C0` is an array: its address stays in `$s1`) | — |
| `func_8007B3B0(obj)` | its update, like `func_8007A36C` without the random roll | (update) | matching | — |
| `func_8007B4B8(caster)` | shock wave (type 0x4E, slot 0x6B, res 0x31C, image `D_8017A8BC` res 0x31D) 50 above the caster with a sound emitter (fx 0x15) in `unk_190`; counted in `D_8017A8A0` | `tu_6BA50/func_8007059C` | matching (`RES()`) | — |
| `func_8007B6B8(obj)` | shock-wave update: grows x by 5.2, y by 2, `ScreenShake(10)`, alpha falls with size; at size `unk_3C` destroys itself and its emitter | (update) | matching | — |
| `func_8007B798(obj)` | the same without the screen shake and `D_8017A8A0` | `func_80083C58` | matching | — |
| `func_8007B848(caster)` | column (type 0x4D, slot 0x6A, res 0x3A2, five images `D_8017A8A8[5]` 0x406..0x40A) at the caster, plus the ring (`func_8007A9BC`, slot 0x6F res 0x5DA, image `D_8017A850` res 0x3A3), sound 0x18 | `tu_6BA50/Hercules_Spells` | matching (`RES()`) | — |
| `func_8007BAD0(obj)` | column update: widens by 3 until `unk_3C`, holds 50 frames, shrinks height by 2 to `unk_50`, then destroys itself and frees tag 0xD when `D_8017A8A0` reaches 0; spins `unk_8 += 0x500` | (update) | matching | — |
| `func_8007BC94(state, vel, kind, intensity)` | creates the weather object (type 0x53): snow (kind 0) or rain streaks (kind 1), its drift, a 15x15 grid of cells (`D_8017A89C`) around the camera with random heights, a double-buffered vertex buffer | `Ambient_InitArea` | NON_MATCHING: store scheduling after the object is created (the creator issue) | — |
| `func_8007BF64(state, vel)` | sets the weather state `D_800BD9D8` and drift `D_800C81A0` | `func_8007BFAC` | matching | — |
| `func_8007BFAC(obj)` | weather update: rotating wind in areas 8/9, intensity fades toward the sector's `D_800BD2D4` | (update) | matching | — |
| `func_8007C344(obj)` | weather draw: one textured quad per visible cell, cells wrap around the camera; returns 1 | (draw) | NON_MATCHING: register allocation | — |
| `func_8007CE1C(pos, slot)` | creates one model layer object (slots 0x73..0x76) at pos | `func_8007CFC8`, `level` | matching (`RES()`) | — |
| `func_8007CFC8(pos)` | creates the four layers | `mojo` | matching | — |
| `func_8007D018(obj)` | layer update: faces the camera, pulses alpha, rotates the model's texture coordinates | (update) | matching | — |
| `func_8007D258(obj)` | draw: sprite plus orange glow (`Draw3DSpriteTex32x32x32Max`, `DrawGourBall`) | (draw) | matching | — |
| `func_8007D2B8(x, y, z, w, h, arg5, arg6, big)` | flame sprite object (type 0x3E) | `mojo` | NON_MATCHING: int→float scheduling (creator issue) | — |
| `func_8007D66C(obj)` | animates (`func_8007E1C0`) and grows a sprite | (update) | matching | — |
| `func_8007D6C4(obj)` | draw: sprite plus pale glow | (draw) | matching | — |
| `func_8007D724(x, y, z)` | growing sprite, icon frames 0x509..0x510; returns the object | ares, minotaur, tu_4A0E0, tu_66C50, tu_6BA50 | matching (`RES()`, `ICON()`) | — |
| `func_8007D8E0(x, y, z)` | growing spark sprite, icon frames 0x4B9..0x4BC | `func_80081BA8` | matching (`RES()`, `ICON()`) | — |
| `func_8007DA5C(obj, color)` | water ripple ring | tu_304C0, tu_66C50, tu_6BA50, tu_72FD0, tu_84A90 | matching (`RES()`, `ICON()`) | — |
| `func_8007DBB8()` | hides the wading ripple `D_800BDCDC` | tu_66C50, tu_6BA50, tu_72FD0 | matching | — |
| `func_8007DBE4(obj, color)` | persistent wading ripple (`D_800BDCDC`) | tu_66C50, tu_6BA50, tu_72FD0 | matching (`RES()`, `ICON()`) | — |
| `func_8007DE30(obj)` | splash update | (update) | matching | — |
| `func_8007DF00(obj, color, high)` | water splash | tu_304C0, tu_66C50, tu_6BA50, tu_72FD0 | NON_MATCHING: allocation of the constant 1 in the final stores | — |
| `func_8007E11C(obj)` | ripple update | (update) | matching | — |
| `func_8007E1C0(obj)` | sprite frame animator over `gIconTable` | `func_8007D2B8`, `func_8007D66C`, `func_8007DBE4`, `func_8007DE30`, tu_0A450 | matching | — |
| `ParticleGen_Create(type, pos, rot, ...)` | particle generator ("pgen", type 0x56, `unk_170 = ParticleGen_Update`, priority 8): copies pos (3 floats) and rot (3 ints), keeps its parameters in `unk_2C..unk_50`, loads 1-2 textures by type into `unk_80`/`unk_84`; unknown types → "Unknown pgen type(a)" | ~30 (see summary) | matching (`RES()`) | `ParticleGen_Create` (tentative) |
| `ParticleGen_Update(obj)` | its state machine ("ptmgr"): 0 allocates `unk_2C` × 0x44-byte particles (`unk_74`) and × 0x80 bytes of Vtx (`unk_78`), 1/3 run the updater of the type, 2 waits `unk_60` frames, frees both and destroys the object | (pre-update) | NON_MATCHING: `$s1`/`$s2` swapped | `ParticleGen_Update` (tentative) |
| `func_8007E7B4(obj)` | type 0x4E: rising particles with random drift, masked colour channels fade with height | `ParticleGen_Update` | NON_MATCHING: scheduling in the position update | — |
| `func_8007ECC8(obj)` | type 0x4D: thrown particles under gravity, bounce losing 1/4 of their speed | `ParticleGen_Update` | matching | — |
| `func_8007F070(obj)` | type 1: ring circling at radius `unk_38`, rising, growing, fading | `ParticleGen_Update` | matching | — |
| `func_8007F4BC(obj)` | types 0x4B/0x4C: smoke along the heading, rises, spins, grows, fades | `ParticleGen_Update` | NON_MATCHING: only a `modern-asn64` hazard-nop difference (see toolchain) | — |
| `func_8007F948(obj)` | type 3: one dust particle per frame with a shared fading alpha (`unk_44`); returns 2 when done | `ParticleGen_Update` | NON_MATCHING: `$s6`/`$s7` swapped | — |
| `func_8007FD20(obj)` | type 4: falling, spinning sparks; with `unk_50` returns 2 after the last of `unk_2C` dies | `ParticleGen_Update` | matching | — |
| `func_800800E4(obj)` | types 2/10/12: burst at the owner (`unk_38` an object, -999 a fixed spot, 0 `D_800BD358`), fades over `unk_50` frames | `ParticleGen_Update` | matching | — |
| `func_800805C4(obj)` | types 7/8: boss shots from the owner (from node `*unk_4C` via `Obj_GetMtxWorldPos` for types 6/9) at the target; hitting the player within 100 (200 when `gBoss->unk_10 == 9`) calls `Obj_TakeDamage`, then per character `Hercules_TakeHit` / `Iolaus_TakeHit` / `Serena_TakeHit`; near a type 18 target turns into a spinning burst; `D_800C818C` disables the damage | `ParticleGen_Update` | NON_MATCHING: stack slots of three locals, one float register | — |
| `func_80080EF0(obj)` | types 5/6/11: burst at the generator, fades over `unk_38` frames; returns 2 when none is alive | `ParticleGen_Update` | matching | — |
| `ParticleGen_Draw(obj)` | pgen draw: per live particle a view-space cull, RGBA16/32 texture load, 4 Vtx rolled by `Mtx3_RotateZ`, `gSP1Quadrangle(0, 3, 2, 1)` | (draw) | NON_MATCHING: register allocation | `ParticleGen_Draw` (tentative) |
| `func_80081BA8(obj, target)` | melee hit effect: rumble, hit sound by target type, then a spark burst (`func_8007D8E0`) or pgen type 0xB, kept in `D_8017A8E0` (one at a time) | tu_304C0, tu_66C50, tu_6BA50 | matching | — |
| `func_80081F10(obj)` | destroy of the `func_80081F48` object: frees `unk_78`, `Obj_Free` | (destroy) | matching | — |
| `func_80081F48(pos, color, count, scale)` | type 0x47 object drawn by `func_80016044`: colour (default white), scale, zeroed buffer of (count + 1) × 32 bytes | `func_80079DC8`, braxis, level, npc, tu_46700 | matching | — |
| `Ambient_Create(mode, kinds, grid)` | ambient particle field (type 0x5C): grid × grid 0x44-byte particles (`Unk_80082A7C`) in a 0x860 × 800 box; kinds 1/2/4/8/0x10 drawn from `D_800B8164` under the `kinds` mask, each with its texture frames in `.bss` and a random mover; waits on `osPiGetStatus` first; unknown kind → "Invalid amb type" | `Ambient_InitArea` | matching (`RES()`, PAL only) | `Ambient_Create` (tentative) |
| `func_80082800(mode, vel)` | sets the ambient fade mode `D_800BD680` (4 = keep) and drift `D_800C8180` | `Ambient_Update` | matching | — |
| `Ambient_Update(obj)` | ambient pre-update: area 9 wind (`D_800B8194`), fade by mode, each particle's update, switches `update` between `Obj_NoOp` and the draw | (pre-update) | matching | `Ambient_Update` (tentative) |
| `func_80082A7C(p)` | mover: drift at a random speed | `Ambient_Update` | matching | — |
| `func_80082C58(p)` | mover: sinusoidal circling | `Ambient_Update` | matching | — |
| `func_80082E50(p)` | mover: falling and swaying (leaves); adds both the sin and cos terms to `pos[0]` (pos[2] probably meant) | `Ambient_Update` | NON_MATCHING: float register allocation | — |
| `Ambient_Draw(obj)` | ambient draw: `G_RM_XLU_SURF`, textures cached by (frame, kind), camera-space quads wrapping around the camera; returns 1 | (draw) | NON_MATCHING: register allocation and scheduling | `Ambient_Draw` (tentative) |
| `func_80083B1C(slot)` | model object type 0x51 (model 0x5DA, image 0x3A3 in `D_8017A854`) | npc | matching (`RES()`) | — |
| `func_80083C58(slot)` | model object type 0x4E, pre-update `func_8007B798`, sound emitter 0x15, image `D_8017A858` (loaded by `Mojo_LoadLevel`) | tu_4A0E0 | matching | — |
| `Ambient_InitArea(area)` | per-area ambient start: areas 8/9 weather (`func_8007BC94`), others `Ambient_Create(1, kinds, grid)` | `tu_0A450/Area_Enter` | matching | `Ambient_InitArea` (tentative) |

## Version differences (lines for `docs/version_diffs.md`)

- PAL loads different resource IDs (its archive is numbered differently, mostly 0x1E..0x20 lower)
  in `func_8007A19C`, `func_8007A510`, `func_8007AFA8`, `func_8007B208`, `func_8007B4B8`,
  `func_8007B848`, `func_8007BC94`, `func_8007CE1C`, `func_8007D2B8`, `func_8007D724`,
  `func_8007D8E0`, `func_8007DA5C`, `func_8007DBE4`, `func_8007DF00`, `ParticleGen_Create`,
  `Ambient_Create`, `func_80083B1C` (`RES(us, pal)`); p1999/p2000 lower IDs ≥ 2006 by 2
  (`func_8007A19C`, `func_8007A510`, `func_8007CE1C`, `func_8007DA5C`, `func_8007DBE4`, as listed).
- PAL: the `gIconTable` slots used by `func_8007D2B8`, `func_8007D724`, `func_8007D8E0`,
  `func_8007DA5C`, `func_8007DBE4`, `func_8007DF00` are 2 higher (`ICON(us)`).
- `docs/version_diffs.md`'s summary list for p1999/p2000 is complete for this TU; the PAL-only
  immediates of `Ambient_Create` and `func_80083B1C` are not mentioned there yet.

## Types

- `Unk_8007E55C` (0x44): particle of a pgen (`types/unknown.h`).
- `Unk_80082A7C` (0x44): ambient particle (`types/unknown.h`). A different layout from
  `Unk_8007E55C` (it has an update pointer at 0x2C and frame list at 0x30; the pgen particle has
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

- Sizes: `D_800BCC60` 0x14 (`Object *[5]`, effect targets), `D_8017A8E8` 0x8 (`s32[2]`, so
  `D_8017A8EC` is its element 1, not a symbol), `D_8017A8A8` 0x14 (`s32[5]`), `D_8017A8C0`,
  `D_8017A8BC`, `D_8017A854` `s32[1]` (their addresses stay in saved registers), the ambient
  frame lists `D_8017A840[4]`, `D_8017A860[4]`, `D_8017A870[4]`, `D_8017A888[5]`,
  `D_8017A8C8[6]`; `D_800B8164` 0x20 (`u8[32]`), `D_800B8184` 0x10 (`u8[16]`; `D_800B8185..87` are
  bytes inside it).
- `D_800BD22C`, `D_800BD24C`, `D_800BD25C`, `D_800BD27C`, `D_800BD29C`, `D_800BD2BC`,
  `D_800BD2C0` are `gIconTable[0xE9]`, `[0xF1]`, `[0xF5]`, `[0xFD]`, `[0x105]`, `[0x10D]`,
  `[0x10E]` (PAL index + 2); the C indexes `gIconTable` instead.
- Notes: `D_800BD2D4` weather intensity of the sector, `D_800BD9D8` weather state (0 off,
  1 steady, 2 changing), `D_800C81A0` weather drift (`f32[3]`), `D_8017A89C` weather cell grid,
  `D_800BDCDC` wading-ripple object, `D_800BD680` ambient fade mode, `D_800C8180` ambient drift
  (`f32[3]`), `D_800C818C` flag that blocks pgen type 7/8 shot damage, `D_8017A8A0` live effect
  count, `D_8017A8E0` current hit effect, `D_8017A858` image of the `func_80083C58` object (also
  declared locally in `mojo.c`; could move to `tu_7A8B0.h`).
- `ParticleGen_Create`'s parameters: arg1 is an `f32 *` position, arg2 an `s32 *` rotation, owner /
  target are objects only for types 2/7/8 (ints otherwise). Changing the prototype means updating
  the `(s32)` casts in its callers (thief, witch, serena, ares, braxis, mojo, tu_56610, minotaur,
  harpy, mnem, tu_54760, ...); not done.

## Toolchain / matching notes

- `modern-asn64.py`: when `mfhi`/`mflo` is followed within two instructions by `mul.s` and then
  `mult`, it inserts both the HI/LO hazard nop and the `mul.s`→`mult` nop; the real asn64 lets
  one nop serve both (ROM `mfhi; mul.s; nop; mult`). This is the only difference left in
  `func_8007F4BC`. Fix belongs in the `mult` branch (skip the `prev_mul` nop right after hazard
  nops); not changed here.
- A global image list whose address stays in a saved register is an array (`D_8017A8C0[1]`).
- `lhu` + `slti` (not `sltiu`) on a `u16` field: the limit was a variable (`func_8007A740`).
- `D_800BDE60[count++] = ...` repeated (strength-reduced to a pointer) reproduces the ROM's
  effect lists; a local pointer `p++` does not.
- `switch` case order decides the order of the case bodies and the constants' registers
  (`func_80079DC8`).
- Particle loops are `for (i...) { p = &particles[i]; ... }`; position updates in x, y, z order
  after the velocity update; `if ((x == 0) & (done != 0))` gives `sltiu`/`and`.
- Statement placement ahead of a run of stores (loads before stores in the ROM) fixed several
  creators.
