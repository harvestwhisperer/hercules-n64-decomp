# src/game/gfx/ska — decompilation notes

## Summary

The SKA skeletal animation player: per object (`Object.unk_178`, a 0x60-byte `SkaAnim`
allocated by `tu_3E260/SkaAnim_Create`), it decodes the key stream of a `ska` resource into node
poses for the object's model, interpolates between keys, blends from the previous animation,
and builds the node matrices. The object also holds the drop shadow (`Shadow_Draw`), which
shares the TU's `.data` run (`sSkaDefaultScaleRange/AC8/AF8`, see `research/tu/review/batch_E.md`).
All 10 functions are in C; 8 match, 2 are `NON_MATCHING`.

Evidence:
- Strings `"SKA is version %d.%02d - expecting version %d.%02d"` and
  `"SKA has %d nodes - parser has %d nodes"` in `ska_load`, through `ska_error` (a variadic stub
  calling `fatal_error(fmt)`).
- `tu_3E260` drives it: `SkaAnim_Create` = `malloc(0x60)` + `ska_anim_init(anim, model)`;
  `ModelActor_Destroy` → `ska_anim_free`; the animation setters (`ModelActor_SetAnim(obj, anim, speed)`
  and six siblings) call `ska_anim_blend(anim, obj->unk_10 == 9 ? 8.0 : 0)` (blend 8 frames for
  object type 9) and `ska_load(anim, Resource_GetSka(slot))`, then copy `anim->time` to
  `obj->unk_124`; the frame advancers (`ModelActor_AnimLoop`, `ModelActor_AnimOnce`, …) call
  `ska_anim_set_time(anim, time)`; `ModelActor_Draw`, `Obj_DrawAttached`, `ModelActor_DrawAttached` call
  `Model_BuildNodeMatrices(model, pose, -1, …)`.
- `sinf`/`cosf`/`guMtxF2L` in `Model_BuildNodeMatrices`; the 3×3 identity `sIdentity3`.
- `Shadow_Draw` is called by `Obj_DrawAll` for the player and the `gShadowObjects` list with
  `(obj->unk_FC, obj->unk_130, 0)`; it uses `Geom_GatherSubset`/`Geom_CastDown`, the collision
  triangles `gModelSlotTris`/`gModelSlotVtx` and builds GBI commands with its own `Vtx` buffer
  `sShadowVtx[2][30]` (`.bss`).

### `ska` resource format (from the decoder; complements `docs/resources.md`)

```
+00 u16 version     0x0100
+02 u16 keyCount
+04 u16 nodeCount   must equal the model's node count
+06 u8  low nibble + 1 = frames per key (keyStep); high nibble + 1 = rotShift
+07 u8  flags; bit 0: scale keys present, and +08 holds f32 scaleRange[2]
+08/+10 bit stream (LSB first within each byte)
```

Stream: one 6-bit code per node (bit 5: node has scale keys, bit 4: translation keys, bits 0–3:
largest rotation width, 15 meaning 17), then `keyCount` keys. A key: [4-bit scale width, only
with flag bit 0], 4-bit rotation width, 4-bit translation width (15 → 17 each); then per node:
- scale (flag bit 0, node bit 5, width ≠ 0): 1 presence bit, then 3 signed values;
- rotation (width > 0): 3-bit axis mask, then per set axis a signed value of
  `min(width, node width)` bits, nonnegative values stored minus one (zero is never coded);
- translation (node bit 4, width ≠ 0): 1 presence bit, then 3 signed values.
Keys 0 and 1 give the per-node delta directly; later keys add to the delta (second
differences); the delta is added to the running values, which start at the bind pose
(`ska_rewind`). Units: scale `scaleRange[0] + v * scaleRange[1]` (default 1 + v·0),
rotation `v * 2π / (1 << rotShift)` radians, translation `v / model->unk_24`.
After the last key the stream rewinds. Frame `t` is key `t / keyStep`, interpolated linearly
with the next key; times wrap over `keyCount - 1` keys.

### Model nodes (as read here; `ModelNode`, 0x28 bytes, `ModelHeader.nodes`)

`+06 s16 childCount`, `+08 s16 *children`, `+10 f32 trans[3]`, `+1C f32 rot[3]` (radians); the
model header's `+0E s16` is the root node and `+24 f32` the translation scale.
`Model_BuildNodeMatrices` accumulates rotations as Euler angles (no matrix product): a node's
rotation is parent angles + own angles, `R = Rz·Ry·Rx` in row-vector form (row 0
`cy·cz, cy·sz, -sy`), each row scaled by the accumulated scale; translation is the parent's plus
the node offset rotated by the parent's R and scaled by the parent's scale; one `Mtx` per node at
`mtx[node]`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `ska_error` | variadic stub → `fatal_error(fmt)` | `ska_load` | matching | (keep) |
| `ska_anim_init` | `(anim, model)`: one `malloc` of 0xE4 per node for pose, blendFrom, chans, value, delta, keyPose[2]; bind pose; keyStep 1, rotShift 9 | `tu_3E260/SkaAnim_Create` | matching | (keep) |
| `ska_anim_free` | frees the node arrays | `tu_3E260/ModelActor_Destroy` | matching | (keep) |
| `ska_anim_blend` | `(anim, frames)`: start a blend from the current pose (copies pose to blendFrom), 0 = none | `tu_3E260` `ModelActor_SetAnim`, `ModelActor_StartAnim`, `ModelActor_RestartAnim`, `ModelActor_RewindAnim`, `ModelActor_SwitchAnim`, `ModelActor_SwitchAnimBlend`, `ModelActor_SetAnimAt` | matching | `ska_anim_blend` (tentative) |
| `ska_load` | `(anim, data)`: checks, header, channel codes, rewind, pose at frame 0 | same seven | matching | (keep) |
| `ska_anim_set_time` | `(anim, time)`: pose at a frame (bind pose without data), two-key cache, blend | `tu_3E260` `ModelActor_AnimLoop`, `ModelActor_AnimOnce`, `ModelActor_AnimSetFraction`, `ModelActor_AnimSetRange`, `ModelActor_RestartAnim`…`ModelActor_SetAnimAt`; `ska_load` | matching | `ska_anim_set_time` (tentative) |
| `ska_rewind` | rewind the stream; values = bind pose in stream units | `ska_load`, `ska_anim_set_time`, `ska_decode_key` | matching | `ska_rewind` (tentative) |
| `ska_decode_key` | decode the next key (format above) into `value[]`, optionally into a pose | `ska_anim_set_time` | NON_MATCHING: same instructions as the ROM (1710), register allocation differs (404 rows) | `ska_decode_key` (tentative) |
| `Model_BuildNodeMatrices` | node matrices, recursive (above) | `tu_3E260` `ModelActor_Draw`, `Obj_DrawAttached`, `ModelActor_DrawAttached`; itself | matching | `Model_BuildNodeMatrices` (tentative) |
| `Shadow_Draw` | drop shadow `(pos, size, flags)`: 16×16 I8 texture `gIconTable+0x6C`, up to 9 upward triangles per frame within `size`, alpha from height above the ground (`gGeomHits[0].pos.y`, not with flags bit 1) and depth, fog with bit 0 | `object/Obj_DrawAll` | matches: `top = rel.y + 5.7` before the `gSPMatrix` store | `Shadow_Draw` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `ska_anim_blend` | `ska_anim_blend` | tentative | saves the pose to blendFrom for N frames |
| `ska_anim_set_time` | `ska_anim_set_time` | tentative | pose for a frame; `time` read back into `obj->unk_124` |
| `ska_rewind` | `ska_rewind` | tentative | stream back to the first key, values to bind pose |
| `ska_decode_key` | `ska_decode_key` | tentative | reads one key of the bit stream |
| `Model_BuildNodeMatrices` | `Model_BuildNodeMatrices` | tentative | per-node `guMtxF2L`, recursive over children |
| `Shadow_Draw` | `Shadow_Draw` | tentative | shadow texture projected on the ground below objects |
| `sSkaDefaultScaleRange` | `sSkaDefaultScaleRange` | tentative | {1, 0}, used when the header has no scale range |
| `sIdentity3` | `sIdentity3` | tentative | 3×3 identity, default parent rotation |
| `sShadowFrame` | `sShadowFrame` | tentative | display list index of the shadow vertex buffer, -1 initially |
| `sShadowVtxCount` | `sShadowVtxCount` | tentative | vertices used this frame (≤ 27) |
| `sShadowVtx` | `sShadowVtx` | tentative | `Vtx[2][30]`, per display list buffer |

## Proposed atlas changes

- New types in `include/types/ska.h`: `SkaAnim` (player, 0x60), `SkaHeader` (`ska` header),
  `SkaChannel` (node channel flags), `SkaKey` (key values, s32), `SkaPose` (pose),
  `ModelNode` (model node). Suggested names: `SkaAnim`, `SkaHeader`, `SkaChannel`,
  `SkaKey`, `SkaPose`, `ModelNode`.
- `Object`: `pad_178` → `SkaAnim *unk_178` (the SKA player; `tu_3E260`).
- `ModelHeader`: `unk_0E` is the root node index; `nodes` could be `ModelNode *` (the code
  casts it through `MODEL_NODE`).
- `.bss`: `sShadowVtx` is `Vtx[2][30]` (0x3C0); `sShadowVtx+0x2`…`sShadowVtx+0xF` are interior labels
  (fields of element 0) — keep as interior or remove; `sShadowVtxCount` is an `s32` padded to 0x10.
- `.data`: `sSkaDefaultScaleRange` `f32[2]`, `sIdentity3` `f32[3][3]`, `sShadowFrame` `s32` (= -1).
- `gGeomHits+0x1C` is `gGeomHits[0].pos.y`; `gGeomSubset+0x4` is `gGeomSubset[0].tri` (interior labels).
- `gIconTable+0x6C` (`tu_0A450`): drop shadow texture resource, added to `tu_0A450.h`.
- `Shadow_Draw`'s existing prototype names its third argument `arg2`; now `flags` (bit 0
  fog, bit 1 no height fade).

## Toolchain / matching notes

- `ska_anim_init`: the malloc size written as the sum of the seven array sizes, and the arrays
  carved from one `u8 *` cursor, match.
- `ska_load`: `u32` channel code (`srl`), and the rotation width compared from a local.
- `ska_anim_set_time`: the negative-time wrap matched only as
  `(keyCount - 1) - (-key % (keyCount - 1))`; the next key as `next < keyCount ? next : 0`.
- `Model_BuildNodeMatrices`: the three parent-space translation terms computed into temporaries before the
  three `+=` reproduce the ROM's schedule; a structure copy `cur = *parent` gives the 4-word
  copy loop.
- `Shadow_Draw`: half the size is an `f64`; the GBI order is combine before alpha compare;
  the triangle is `gSP1Triangle(…, 0, 2, 1, 0)`; `top = rel.y + 5.7` comes before the
  `gSPMatrix` store (after it, the store may alias `rel.y`, which is reloaded from the stack).
- `ska_decode_key` (NON_MATCHING, 404 rows, same 1710 instructions): the reader macro
  `SKA_PEEK` is a `switch (n)` with a constant mask per width 1..7 (width 1 has no
  straddle test; width 2 straddles only at bit 7, `(p[0] >> 7 | p[1] << 1) & 3`); with a
  constant `n` it folds to one case, and the residual width of a multi-byte read gives the
  nine jump tables. The nine per-axis values are scalars (`scaleX`..`transZ`; arrays put them
  on the stack, 1704 rows). The byte loop ORs into `dst` in both arms of `if (bit == 0)`
  (the `sllv` is duplicated in the ROM; 469 -> 408 rows). Remaining: global-alloc order. The
  ROM allocates `shift_` ($a3) and `transZ`/`n` ($t0) before `p` ($t1); ours has priorities
  `transZ` 1.89 > `p` 1.83 > `shift_` 1.70 (floor_log2(refs) * refs / live), so `p` takes
  `$t0` and everything after it shifts by one register; `scaleBits`/`transBits` ($s5/$s4)
  are swapped (0.0575 vs 0.0568). Declaration order has no effect (150 random orders).

Version diffs: none (all 10 functions `same` in p1999, p2000 and PAL).

## Identification pass (data)

- Type names proposed: `SkaAnim` (`SkaAnim`), `SkaHeader` (`SkaHeader`), `SkaChannel`
  (`SkaChannel`), `SkaKey` (`SkaKey`), `SkaPose` (`SkaPose`); fields were already named.
- `MODEL_NODE` now indexes the typed `ModelHeader.nodes` directly.
- `gShadowObjects` (`Object *[50]`, filled by `ModelActor_Draw`, `Obj_DrawModel`, `Mojo_LoadLevel`,
  drawn by `Obj_DrawAll` through `Shadow_Draw`) is declared once, in `ska.h`; its count
  `gShadowCount` → `gShadowCount` (rename map). `Shadow_Draw`'s third parameter is `flags`.
- Sizes: `sSkaDefaultScaleRange` 0x8, `sIdentity3` 0x24, `sShadowVtx` 0x3C0.
