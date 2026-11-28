# TU cut review, batch D

TUs: `tu_2E080`, `tu_3E260`.

Every `open ro ok` candidate here has gap 0 and is 16-aligned in all four versions (`game_text.tsv`). Padding in `.text` therefore decides nothing. The evidence used is:
- zero padding in `.rodata` that intra-object alignment does not explain;
- `.data` layout, i.e. a small static followed by zero fill up to a 16-byte boundary;
- the call graph, in particular "static-like" callees: functions with no caller outside the TU and no function-pointer reference from `.data`;
- content (m2c, strings).

**Rodata method.** I scanned the game `.rodata` from `0x80001A00` to `0x80002E00` for zero words that are not needed by the next item's 8-byte alignment (a `.double` or a `jtbl`; SN aligns every jump table to 8). Only two exist:
- `0x80001ADC`: the known start of `tu_2E080`, which validates the method.
- `0x80001BDC`: see cut 1 below.

The trailing zero word of `jtbl_80002780`, before `0x800027A0`, is likewise unexplained and confirms the existing `tu_3E260` start. All three pads are present in every version (us/p1999 `0x80001BDC`, pal `0x80001C0C`).

## src/game/world/collision (us 2E080-3E260)

**Purpose.** The TU holds three groups:
- **World collision.** Object-vs-geometry tests on AABBs. It uses collision buffers `gModelSlotTris`/`gModelSlotVtx`/`gGeomSubset`/`D_801466B4` and the triangle arrays `gModelSlotBoundsMax`/`gModelSlotBoundsMin`, the latter shared with the DL interpreters in `tu_3E260`.
- **Object interaction / behaviour helpers.** These cover distances, facing, hit tests, pickups ("%d Dinars", "+100 Health", potions) and sectors ("ObjectisInSector()").
- **Level module.** It contains:
  - the 64-entry level table `gLevelTable` (`{u32 res, u32 res, char name[12]}`: "farm", "forest", "traycus", …, "titlelev", "demo1"…);
  - per-level environment setup and per-level script init;
  - the level-specific scripts (DLCHER_*, DLFORES_*, DLHIND_*);
  - the front end ("Unknown FE state"), the demo ("unknown demo state") and story ("Bad story command") state machines.

```
src/game/world/collision SwapF32 candidate world collision (AABB helpers + sweep tests)
src/game/world/actor Obj_Distance candidate rodata pad at 0x80001BDC; distance helpers + object interaction
src/game/world/level Level_SetupEnvironment candidate data pad after s16 sLockOnIndex; level table/setup/scripts/FE/demo/story
```

### Cut 1: `Obj_Distance` → `src/game/world/actor`

There is high confidence that a cut lies at `8002F8C0` or `8002F9F0`, and medium confidence that it is exactly `8002F8C0`.

- **Rodata.** `D_80001BD8` (float 50, last constant of `Obj_CollideWalls`) is followed by a zero word at `0x80001BDC`. The next label, `D_80001BE0`, is a plain float (`PushBlock_Init`), so no 8-byte alignment explains the zero word. It can only be the 16-byte pad at the end of an object's `.rodata`. The functions between `EAF8` and `FBDC` (`8002F8C0`…`8002FAD4`) have no rodata, so the new object starts at one of the two `ro ok` points in that run: `8002F8C0` or `8002F9F0`.
- **Call graph.** The static-like helpers `8002D480`/`8002D494`/`8002D4EC` (swap floats, offset AABB, union AABB) are called only by `8002D5B4`/`8002EAF8`. Group A calls nothing after the cut. Group B reaches A only through `8002D5B4` and `8002E16C`, which are public: they have 30+ and 3 external callers.
- **Content.** Group A works on boxes/vectors against world geometry, through `tu_26510`'s vector API. From `8002F8C0` on, the code works on object structs: position at `+0xFC/+0x100/+0x104`, callbacks at `+0x16C/+0x170`.
- **Why `8002F8C0` over `8002F9F0`.** `8002F8C0` (obj–obj distance, caches it in `+0xB0`), `8002F98C` (obj–point 2D), `8002F9F0` (obj–point 3D) and `8002FA68` (point–point 3D) form one family of `sqrtf` distance helpers. A cut at `8002F9F0` would split the family.

### Cut 2: `Level_SetupEnvironment` → `src/game/world/level` (high confidence)

- **.data.** `sLockOnIndex` is the function-static `s16` round-robin counter of `LockOn_Next`; it is accessed only by `lh`/`sh`. Bytes `0x800B5482`–`0x800B548F` are zero, which is padding to 16. A new `.data` piece starts at `0x800B5490`. From there, `.data` runs with no 16-aligned break to `0x800B5AB0` (`tu_3E260`), in source order:
  - `gCreditsStringsId/94/98` (story text state, used only by `8003CE94`/`8003D298`);
  - the level table at `549C` (64 × 0x14 = 0x500 bytes, exactly up to `599C`);
  - `599C`/`59B4`/`59CC` (level scripts `80038BC8`, `80039528`/`800397A4`, `8003A194`);
  - `59D0-D4` (FE `8003B684`) and `59D6/D8` (demo `8003C820`);
  - `59DC`/`59E0`/`5A00` (story `8003CBDC`/`8003D298`).

  `5490`→`549C`→`599C`→`59B4`→`59CC` are contiguous and not 16-aligned. So the story variables, the level table and the level-script data are one object's `.data`, and nothing in it is referenced from before `80035610`.
- **Call graph.** Only two in-TU calls cross this point, versus 12–39 at every other candidate after `8002F8C0`:
  - `80039054→8002FBDC`: `8002FBDC` is public, since `tu_5EF90` calls it.
  - `8003266C→800381EC`: `800381EC` is a DL-level object callback that sits among the other level-script functions. It must be global, and `8003266C` already uses that level's common globals `gGrypStatue0…`/`gAstrGong0…`.
- **Content.**
  - `80035610` is a switch over level ids 0–0x3F, setting fog/light colours per level. That matches the 64-entry level table, and case 0x2C ("titlelev", table entry 44) calls the FE setup `8003C4CC`.
  - `800375B0` is the sibling switch for per-level script init. Both `80035610` and `800375B0` are called once from `tu_0A450`.

### Rejected `ro ok` candidates in tu_2E080

- `8002E760`: reject (medium-high). `8002D5B4→8002EAF8` and `8002EAF8→8002D480`/`8002D494` would cross it, and all three callees are static-like. `8002EAF8`'s rodata (`1B9C`) also follows `8002E760`'s jump table without a gap.
- `8002F9F0`: alternative to `8002F8C0` (see cut 1). It would split the distance-helper family.
- `80030EF0`, `80031380`, `80031720`, `80031770`, `80031AB0`, `80031FB0`, `80032960`, `800338C0`, `800349A0`, `80034F30`: reject (medium-high). Static-like links span the whole middle group:
  - `8002FC2C` installs `&Throwable_Update` as its update callback (`+0x170`); `80035330` has no other reference.
  - `80030468` installs `&Obj_FallToFloor`.
  - `80030588` calls `800347F4`.
  - `800319B4` installs `&Actor_HeldUpdate`.
  - `800323E4` calls `80033B34`.

  Each candidate also has 12–39 crossing calls. The `.data` of the middle group is a single piece (`gLevelLowestY`? and `sLockOnIndex`).
  - `80031720`: its only caller is `80031624`, just before it (a sort helper).
  - `800349A0`/`80034F30`: they would separate `8003541C`/`8003547C`/`80035550` (object utilities used all over the middle group) from their callers.
- `80035330`: reject. It is `8002FC2C`'s callback, and `8003541C`/`8003547C`/`80035550` after it are object utilities, not level code.
- `800375B0`: reject (medium). `80035610` would be left alone, calling the static-like FE init `8003C4CC` at the far end. Both are level-id switches called from `tu_0A450`.
- `800376F0`, `80038880`: reject (high). They would split dispatcher `800375B0` from its 17 static-like case handlers.
- `8003A580` (FE start): reject (low-medium); it is the only plausible further cut. In favour: FE `.data` begins at the 16-aligned `sSfxLevelChanged`, and the "Unknown FE state" string is there. Against:
  - `80038520`/`8003A34C` (level scripts) call the static-like `8003D5F8` at the TU end.
  - `80035610` calls `8003C4CC`.
  - The story's own variables `gCreditsStringsId-98` sit in the level-table piece, so story code (after `8003A580`) would reference another object's data.

**Other notes.**
- `SwitchObj_RemovePressed`/`Obj_ReplaceModel` at the end of the level module are level helpers (kill flagged objects, spawn replacement). `8003D4CC` is public (`tu_5EF90`, `tu_63E70`).
- `Obj_PushOutOfBox` (collision, called by `tu_0A450`) reads the triangle arrays `gModelSlotBoundsMax`/`gModelSlotBoundsMin`, which `tu_3E260`'s DL interpreters fill. That is consistent with group A being collision.

## src/game/gfx/model (us 3E260-42CF0)

**Purpose.** Animated-model actor code:
- creation (`8003F8D4`: allocates the object, attaches an animation instance from `tu_42CF0` at `+0x178`, sets draw callback `8003D700`);
- drawing with shadows (`8003D700`, "Too many shadows. Max %d");
- animation frame/advance helpers (`8003F9E4`…`800400D8`, via `ska_anim_blend`/`ska_load`/`ska_anim_set_time`);
- two display-list interpreters (`80040184` "BAD RSP COMMAND2", `800411C0` with "VTXLOAD"/"TRI"/"TLOD"/"BAD RSP COMMAND3") that fill the geometry buffers `gModelSlotBoundsMax`/`gModelSlotBoundsMin`/`gModelSlotTriCount`.

```
src/game/gfx/model CheckRdramAddr candidate model actors: shadows/animation helpers/DL interpreters; no cut
```

**Cuts.** None proposed. Every candidate is crossed by static-like calls:
- `8003D700`: reject (high). `8003D660` (pointer range check, "below/above 0x%x") is called only by `8003D700`/`8003F3F4`, and `8003D6B8` only by `8003F8D4`. Both would be stranded before the cut.
- `8003FA90`: reject (high).
  - `8003D700→8004200C` crosses it; `8004200C` is static-like (camera-relative visibility test) at the TU end.
  - The function-static flag `gModelRgba16Repeat` is set by `8003F874` and read by `800411C0`. It is `tu_3E260`'s only `.data`: one word followed by 12 zero bytes up to `tu_42CF0`'s piece, so it is static to one object.
  - `8003FA90` is the clamped twin of `8003F9E4`.
- `8003FC00`: reject (high). Same reasons, and it sits in the middle of the `+0x178` animation helper family.
- `80040184` is `no` and `800411C0` is `ro SHARED`, so the DL interpreters cannot start their own object either.

## Name suggestions (evidence-backed; for the coordinator to apply)

| symbol | suggestion | evidence |
|---|---|---|
| `ObjectisInSector` | `ObjectisInSector` | Its own error message "ObjectisInSector(): Couldn't find sector id:%d\n" (`D_80001F3C`), printed via `fatal_error` |
| `gLevelTable` | `gLevelTable` (type `{u32,u32,char[12]}`[64]) | 64 entries × 0x14 of resource-id pairs + level names; ids indexed by the 0–0x3F level switch in `80035610` |
| `Level_SetupEnvironment` | `Level_SetupEnvironment` (tentative) | switch on level id 0–0x3F setting fog/light colours; case 0x2C ("titlelev") → FE setup |
| `Level_InitScripts` | `Level_InitScripts` (tentative) | switch on level id → per-level DL* script setup functions |
| `FrontEnd_Init` | `FrontEnd_Init` (tentative) | creates the FE objects with callbacks `8003A580` (state machine) and `8003A6F4`/`8003B250`/`8003B550`/`8003B684`/`8003C0FC`; level 0x2C = "titlelev" |
| `FrontEnd_Update` | `FrontEnd_Update` (tentative) | "Unknown FE state:%d\n" |
| `Demo_Update` | `Demo_Update` (tentative) | "unknown demo state:%d\n" |
| `Story_Command` | `Story_Command` (tentative) | "Bad story command:%d\n"; commands 1–7 |
| `ModelActor_Draw` | `ModelActor_Draw` (tentative) | installed as `+0x16C` by `8003F8D4`; "Too many shadows. Max %d\n" |
| `Model_Convert` / `Model_ConvertMode2` | DL interpreter 2 / 3 (tentative) | "BAD RSP COMMAND2" / "BAD RSP COMMAND3", "VTXLOAD num=%d…", "TRI %d,%d,%d" |
| `Obj_Distance`, `Obj_DistanceXZ`, `Obj_DistanceTo`, `Vec3_Distance` | obj–obj distance, obj–point 2D, obj–point 3D, vec3 distance | m2c: sqrtf of the position deltas at `+0xFC/+0x100/+0x104` |

TU file names (suggestions only, no `__FILE__` strings found):
- `tu_2E080` → `collision`;
- `tu_304C0` → an object-interaction name;
- `tu_36210` → `level`, which holds the level table and the level-id switches;
- `tu_3E260` → a model-actor name.

Keep the `tu_` ids until stronger evidence appears.

**Existing starts.**
- Both TU starts are confirmed by unexplained `.rodata` zero pads: before `0x80001AE0` and before `0x800027A0`.
- `tu_3E260`'s `.text` start has a real gap only in pal (4 bytes). In the other versions it rests on the `.rodata` pad.
