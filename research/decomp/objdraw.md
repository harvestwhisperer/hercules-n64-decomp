# src/game/gfx/objdraw — object draw callbacks and immediate-mode effects

## Summary

Object draw routines and a few immediate-mode drawing helpers. Evidence:

- Four `"<Name>() no more vtxs. Used:(%d)\n"` strings name `DrawTrailEffect`,
  `DrawScreenGourQuad`, `Draw3DSprite` and `DrawGourBall`; the same message style is used by
  `Draw3DSpriteTex32x32x32Max` (tu_1FCA0), so the drawing code is spread over several TUs.
- Most functions are `Object` callbacks stored in `obj->update` (0x16C) by `level`
  (`Level_SetupEnvironment`, `GosPedestal_Update`, ...), `tu_7A8B0`, `mojo`, `mnem`, `camera`,
  `tu_0A450`. They share one shape: camera-relative position (`unk_FC - gCamera->unk_FC`)
  rotated into view space by `gViewRot` and stored in `obj->pos`, a per-axis range test,
  `Obj_SetDrawState` (texture/render state), a rotation matrix (`Mtx3i_*` fixed point or `Mtx3_*`
  float) passed to `RotMat_LoadObj` / `RotMat_LoadObjF`, then `gSPDisplayList(obj->unk_17C)` and
  `TexState_Set(-1)`. They return TRUE when drawn, FALSE when culled.
- Translucency: `gDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, ...)`, `SetPrimColor(r, g, b, a)` (prim
  color) and a texel-alpha × prim-alpha combiner, used when `obj->unk_18` (alpha) < 255.
- Dynamic vertices come from the per-frame stack in `src/game/core/memory` (`DynVtx_Begin` checks
  room, `gDynVtx[]`, `DynVtx_Commit` commits).
- `Camera_SetViewRotation` builds the view rotation (`gViewRoti` fixed point, `gViewRot` float, and
  the inverse `gViewRotInv`) from the camera object's angles and is called by every camera mode in
  `src/game/gfx/camera`.
- Owned `.bss`: `sLightningActive` (lightning flash active), `sTexScrollS`/`sTexScrollT` (last texture
  scroll s/t of `Obj_DrawModelScroll`), `sSavedAmbient[3]` / `sSavedLight1Color[3]` (saved ambient and light 1
  colors, bytes) and `sTintR`/`B4`/`B8` (tint r/g/b, 255 = none).

## Functions (ROM order)

| function | what it does | callers | status | proposed name |
|---|---|---|---|---|
| `Obj_InViewRange` | TRUE if the object is within `range` of the camera on every world and view axis (leaves view pos in `obj->pos`) | `Draw3DSprite` | matching | `Obj_InViewRange` (tentative) |
| `Obj_SetDrawState` | `TexState_Set(-1)`, `TexState_Set(0x57)`, `RenderState_Set(obj->unk_14)` | 7 draw functions in tu_1FCA0, tu_3E260 (`ModelActor_Draw`), tu_7A8B0, here | matching | `Obj_SetDrawState` (tentative) |
| `Obj_DrawModel` | model draw, fixed-point rotation, 16000 range; queues type 0x46 objects in `gShadowObjects` (`"Too many shadows. Max %d"`) | update ptr (tu_0A450, tu_272F0, tu_7A8B0) | matching | `Obj_DrawModel` (tentative) |
| `Obj_FollowPlayerNode` | places the object at model matrix `*unk_AC` of `gPlayer` (via `Obj_GetMtxWorldPos`), sets `unk_34` | update ptr (tu_7A8B0) | matching | — |
| `Obj_GetMtxWorldPos` | world position of a model matrix's translation (`Mtx *` or index into `gRotMats`), turned by the object's heading | `Mnem_Update`, tu_304C0, tu_7A8B0, here | matching | `Obj_GetMtxWorldPos` (tentative) |
| `Obj_DrawModelF` | model draw, float rotation, 16000 range | update ptr (level, mojo) | matching | `Obj_DrawModelF` (tentative) |
| `Obj_DrawModelAnimTex` | model draw with animated RGBA16/32 image texture (`unk_40` list of resource ids, `unk_2C` frame, `unk_30` count, `unk_48` delay), texture scroll `unk_54/58` by `unk_5C/60`, tint `unk_68..70` | update ptr (tu_7A8B0) | matching | — |
| `DrawTrailEffect` | ribbon trail behind two points in a model matrix: ring buffer of positions, double-sided quads, fading alpha; `unk_50` commands -50/0xFFFF/-60 | `Warrior_Draw` (ares), `TrailEffect_Create` | matches | named (string) |
| `Obj_DrawModelProp` | model draw, float rotation, range `unk_58`; alpha `unk_54` when `unk_C8 == -1`, else shade fade `unk_28` by `unk_88`; queues type 0x1E in `gShadowObjects` | update ptr (level, mojo, mnem, tu_0A450, tu_304C0) | matching | — |
| `Obj_DrawModelPulse` | model draw (fixed point) with pulsing grey prim color (`MulCos(127, gTimeTicks * 400)`) | update ptr (mojo) | matching | — |
| `SceneLights_Save` | saves ambient/light 1 colors of `gSceneLights` into `sSavedAmbient/AC`, resets tint to 255, clears `unk_90` | `Level_SetupEnvironment` | matching | `SceneLights_Save` (tentative) |
| `Sky_Draw` | lighting effect object: mode `unk_90` 0 restore, 1 dim, 2 flicker, 3 lightning (`guRandom`), `Lights_Set(gSceneLights)`; passes tint to `unk_98`; draws itself camera-centred, spun by `unk_8C` | update ptr (`Level_SetupEnvironment`, 20 sites) | NON_MATCHING: `&&` result in `$a0` instead of `$v0` (rest identical) | — |
| `Camera_SetViewRotation` | view rotation from camera angles → `gViewRoti`, `gViewRot`, `gViewRotInv`; then `Gfx_SetupView` | 9 camera modes, `Camera_Create` | matching | `Camera_SetViewRotation` (tentative) |
| `Obj_DrawModelScroll` | model draw with alpha `unk_54`, texture scroll `unk_3C/40` by `unk_34/38` (negative = every n frames) | update ptr (collision, mojo) | matching (one mask variable per axis) | — |
| `Obj_DrawModelTile32` | model draw with alpha `unk_54` and a 32×32 render tile | update ptr (mojo) | matching | — |
| `DrawScreenGourQuad` | screen quad with four Gouraud corner colors at a prim depth | dialog, fade, pause, tu_0A450 | NON_MATCHING: return value built in `$a0` | named (string) |
| `DrawScreenRect` | `gDPFillRectangle` in one prim color at a prim depth | `Hud_DrawHealthBar/A724/A8E8` | matching | `DrawScreenRect` (tentative) |
| `Draw3DSprite` | textured square sprite (image resource `unk_1C`), billboard mode `unk_3C` 0..4 | no direct reference found | matching (4-argument `LoadSpriteTex32` call through a cast) | named (string) |
| `Obj_DrawDisc` | flat disc (triangle fan, `unk_38` segments) at an object or a parent's model matrix, double-buffered vertices at `unk_78` | update ptr (tu_7A8B0) | matching | — |
| `DrawGourBall` | camera-facing Gouraud disc on the dynamic vertex stack (args pos, rgba, segments, angle, scale) | `Sprite_DrawGlow`, `Spark_Draw` | matching | named (string) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Obj_InViewRange` | `Obj_InViewRange` | tentative | behaviour |
| `Obj_SetDrawState` | `Obj_SetDrawState` | tentative | TexState/RenderState from `unk_14` |
| `Obj_GetMtxWorldPos` | `Obj_GetMtxWorldPos` | tentative | `guMtxL2F` + translation + heading |
| `SceneLights_Save` | `SceneLights_Save` | tentative | copies `gSceneLights[0..2]`, `[6..8]` |
| `Camera_SetViewRotation` | `Camera_SetViewRotation` | tentative | writes the three view rotation globals, called by all camera modes |
| `DrawScreenRect` | `DrawScreenRect` | tentative | `gDPFillRectangle`, sibling of `DrawScreenGourQuad` |
| `gViewRotInv` | `gViewRotInv` | tentative | inverse of `gViewRot` |
| `sLightningActive` | — | | lightning flash active |

## Proposed atlas changes

- New type `RscImage` in `types/rsc.h` (the `image` resource header of docs/resources.md:
  width, height, depth 16/32, unk_C, texels). Other image users (tu_1FCA0 `DrawImage`,
  `DrawScrollingTile`) can use it.
- `Object`: split `pad_C8` into `s32 unk_C8` (done; offsets unchanged). Would change (report
  only): `unk_98` → `Object *` (`Sky_Draw` target of the tint), `unk_5C` → `Object *`
  parent (`Obj_DrawDisc`), `unk_40` is a pointer (resource-id list in `Obj_DrawModelAnimTex`,
  position ring buffer in `DrawTrailEffect`), `unk_30`/`unk_34` pointers in `DrawTrailEffect`.
- `Object.update` is `void (*)(Object *)` but most draw callbacks return s32 (TRUE drawn);
  `tu_272F0.c` now warns "assignment from incompatible pointer type" for `Obj_DrawModel`.
  Suggest `s32 (*update)(struct Object *)` or a cast at the assignment.
- `Gfx_SetupView` (main.h `void(void)`) is called with three s32 (camera position, truncated)
  from `Camera_SetViewRotation`; the C uses a function-pointer cast. The prototype could become
  `void Gfx_SetupView(s32 x, s32 y, s32 z)` with unused parameters.
- `gSceneLights` is `s32[15]`; `gSceneLights+0x4`, `gSceneLights+0x8`, `gSceneLights+0x18`..`A8` are its elements
  1, 2, 6..8 (not separate symbols). `gPlayerNodePos` is `f32[3]` (`gPlayerNodePos+0x4/60` are elements).
- Sizes: `sSavedAmbient`, `sSavedLight1Color` u8[3]; `gViewRotInv` f32[3][3] (0x24).
- `DrawScreenGourQuad` returns s32 (header updated); `Obj_DrawModelProp`, `Obj_DrawModel` return s32.

## Toolchain / matching notes

- Custom combiners are written with `gDPSetCombineLERP`; `G_CC_MODULATERGBA_PRIM`,
  `G_CC_MODULATEIDECALA_PRIM`, `G_CC_PRIMITIVE` match named modes. Texture loads match
  `gDPLoadTextureBlock` (clamp), and an open-coded scrolling variant without the final
  `gDPSetTileSize`.
- `obj->unk_2C++` placed last before its test avoids a reload; scaled angles
  `a = obj->unk_8; a *= 3.1415927f / 32768.0;` give the ROM's float→double→float sequence.
- Range clamp `if (range <= 0 || range > 32000)` gives the ROM's unsigned range test here.
- `x < 0 ? 0 : (x > 255 ? 255 : x)` matches the alpha clamp; `if/else if` does not.
- An array global (`gSceneLights[i]`, `sSavedAmbient[i]`) vs separate scalars (`sTintR..B8`)
  decides store scheduling in `SceneLights_Save`/`Sky_Draw`.
- "Too many shadows" is a plain literal once both users were C.
- No version differences (research/version_map): no `#if` blocks.
- `Obj_DrawModelScroll`: one `mask` per axis (`maskS`, `maskT`). With a shared `mask`, `speed` is
  tied to the mask and `ABS` is done in place (`bltzl`/`negu`), so both adds use one register and
  jump2 merges them; the ROM keeps `speed` in `$a0` and copies it for `ABS` (`bgez`/`move`/`negu`).
- `Draw3DSprite`: the colour is read as `b = color; color = b; g = b >> 8; b = b >> 16;` with the
  `& 0xFF` masks as separate statements. With `(color >> 8) & 0xFF` on the loaded word, combine
  narrows it to `lbu` (it keeps the load and adds a byte load per use). `0x7C0` is two variables
  (`sMax` in `$fp`; `tMax` not allocated, so reload rematerializes it each use), an unused
  `f32 d[3]` gives the ROM's 0xA0 frame, and the depth choice is two `LoadSpriteTex32` calls that
  jump2 merges (`li $a0, 16` in the branch delay slot). The ROM passes a fourth argument (0) that
  `LoadSpriteTex32` does not use.
- `DrawTrailEffect`: loop 2 counts with `j` from `i = DynVtx_Begin(n)` (the first loop's counter
  reused for the base, `k` the ring index), `(j - i) % 2 == 0` (sltiu; `& 1` gives xori), the
  colour reset reads `alpha = (u8)baseAlpha` first, the fade is `a = alpha = a >> 1;`, `points`
  is loaded between `mtx` and `ends`, and `side = i % 2` selects the end. `r`, `g`, `b`, `a` are
  `u8` (QImode, not promoted: `r` is spilled as a byte at sp+0x47). Both clear branches load
  `points = obj->vars.trail.points;` and pass it to `memset`: the four extra references raise
  `points` to 9 refs over 140 insns (global-alloc priority 0.193, above `step`'s 4 over 43,
  0.186), so `points` takes `$s5` before `step`, which with `&v[2]` takes `$s6` as in the ROM.

## Identification pass (data)

- `gSceneLights` (`s32[15]`, the `Lights_Set` parameter block) is declared once, in `tu_13540.h`.
- `.bss` names in the rename map: `sLightningActive`, `sTexScrollS/T`, `sSavedAmbient`,
  `sSavedLight1Color`, `sTintR/G/B`. `gPlayerNodePos` (→ `gPlayerNodePos`): world position of the
  player node followed by `Obj_FollowPlayerNode` objects and the `tu_7A8B0` glows.
- View rotation: `gViewRot` → `gViewRot`, `gViewRoti` → `gViewRoti` (with `gViewRotInv`).
- `Sky_Draw` (→ `Sky_Draw`): draws itself centred on the camera horizontally, spun about y
  (a sky), and runs the scene light effects.
- TU name proposed: `src/game/gfx/objdraw` (draw callbacks and immediate-mode helpers).

## Object views

Draw callbacks read their objects through the `ObjectVars` views: `Obj_DrawModelAnimTex` →
`animTex`, `DrawTrailEffect` → `trail` (`TrailEffect_Create`, game.c), `Obj_DrawDisc` → `disc`,
`Draw3DSprite` → `sprite3D`, `Obj_FollowPlayerNode` → `spell.ready` (all `types/vars_effect.h`);
`Obj_DrawModelProp`, `Obj_DrawModelScroll`, `Obj_DrawModelTile32` → the shared `prop` view
(`types/vars_actor.h`). `Sky_Draw` and `SceneLights_Save` (sky objects of `Level_SetupEnvironment`)
use `sky` (SkyVars, `types/vars_world.h`).

## Naming pass (remaining placeholders)

Naming pass (remaining placeholders):

- `Obj_DrawModelProp` (tentative). The default draw of display-list props:
  float rotation, cull range `prop.cullRange` (1..32000, else 32000), translucent with
  `obj->alpha` < 255 or with `prop.alpha` when `unk_C8 == -1`, else a hit-flash shade from
  `unk_28` fading by `prop.flashStep` (-1 = fixed cyan); type 0x1E objects go into
  `gShadowObjects`. Stored as `draw` by `Mojo_SetDrawClass` (classes 0 opaque, 2 translucent),
  `Mojo_LoadLevel`, the level door scripts, `Obj_Release`/`Obj_Throw`/`Actor_HeldUpdate`
  (throwables and townspeople), `game.c` pieces and Mnemosyne's rock. Kept in the
  `Obj_DrawModel*` family of the file; `Prop_Draw` is the alternative if the view name should
  lead.
- `Obj_DrawModelPulse` (tentative). Fixed-point rotation, no culling, prim
  color grey `255 - (MulCos(127, gTimeTicks * 400) + 128) / 2` with `obj->alpha`. Only user:
  `Mojo_SetDrawClass` class 3 (translucent pulsing; alpha 0x20, priority 7). No level uses
  class 3 (research/decomp/mojo.md).
- `Obj_DrawModelTile32` (tentative). As `Obj_DrawModelScroll` without the
  scroll: `prop.alpha` clamped 0..255, render tile fixed at (0, 0)-(32, 32). Only user:
  `Mojo_SetDrawClass` class 11 (cloud render mode, model mode 2).
