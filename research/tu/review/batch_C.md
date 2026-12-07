# TU cut review, batch C

TUs: `tu_1F3B0`, `tu_1FCA0`, `tu_23C40`, `tu_24080`, `tu_24270`, `tu_25AE0`, `tu_26130`, `tu_26510`,
`tu_27150`, `tu_272F0`, `tu_27750`, `tu_27F10`, `tu_2ABE0`.
Every `open ro ok` candidate here has a zero text gap in all four versions (`game_text.tsv`). So each verdict
rests on content, the call graph, and .rodata/.data layout. The .data arguments assume what
`docs/rom_layout.md` states: each object's .data piece starts 16-aligned, and .data is in object order.

Summary: **two cuts proposed**: `tu_26510` at `Mtx3_RotateX` (high) and `tu_27750` at `zlib_YieldHook` (medium).
The PAL-only functions belong to `tu_27F10`'s single object, which has no cuts.

---

## src/game/core/string (us 1F3B0-1FCA0)

**Purpose.** The game's own string/ctype library, with non-standard return values (memcpy/memset return the
end pointer). The functions are: strcmp, strlen, memcpy, strchr, memmove, memset, strcpy, strncpy, strcat, stricmp, strnicmp, strncmp,
itoa (digit table `sDigitChars` = "0123456789ABCDEF..."), ftoa (uses ipow `ipow`), isprint, isalpha,
isdigit, toupper, tolower, strlwr, strupr, atoi and atof (.rodata 1.0, -1.0, 48.0).

```
src/game/core/string strcmp candidate pad; private string/ctype library; no cut
```

**Cuts.** None.
- `stricmp` (stricmp), `strnicmp` (strnicmp): reject. Both call toupper `toupper`, which has no
  other callers anywhere and sits later in the file, so it reads as a static helper. strncmp `strncmp`
  (`no`) follows them, so a cut here would also split the strcmp family.
- `ftoa` (ftoa): reject. It shares the digit table `sDigitChars` with itoa `itoa` just before it,
  and it continues the same number-to-string pair. The .data has one owner run (`sDigitChars` only).

## src/game/gfx/draw2d (us 1FCA0-23C40)

**Purpose.** 2D text and sprite drawing:
- font select (`Text_SetFont`, "Bad fontid:%d\n"), with fonts 0/1 described in `.data` `gFont0`/`gFontDigits` (bitmaps `gFont0Glyphs`, `gFontDigitsGlyphs`)
- the per-character draw callback `gTextCharFunc` → `Text_PutChar`, plus puts/centered puts/putint, text position and colour
- textured rectangle and sprite blits (CI8 with TLUT, RGBA)
- palette alpha-bit helpers (`800205C8`…`80020680`)
- `Draw3DSpriteTex32x32x32Max` "Draw3DSpriteTex32x32x32Max() no more vtxs"

```
src/game/gfx/draw2d Text_SetFont candidate pad; font/text + 2D sprite drawing; no cut
```

**Cuts.** None. The text and sprite parts look like different topics, but no legal boundary separates them.
- `Text_PutInt`: reject (high). It is putint, printing through the text char callback `gTextCharFunc`, so it is
  text code. Every function between it and the sprite code is `no`. Also, `.data` `gTextG` (text colour,
  used by `8001F21C`…) is directly followed by `sDissolveOfsS`/`sDissolveOfsT`, which `Dissolve_Update` uses (screen-shake
  offsets). No 16-aligned .data boundary can fall between them.
- `Tlut_ClearAlphaAt`, `Tlut_ClearAlphaAll`: reject (medium-high). These are palette alpha-bit helpers that belong with the CI sprite
  blitters. On .data, `sDissolveOfsT` (`8001FF08`, before the cut) is directly followed by `sPanoramaScrollS`/`sPanoramaScrollT`, which only
  `DrawScrollingPanorama` uses (after the cut). There is no 16-aligned point between them.
- Note: `.rodata` `D_80001520` is 16-aligned only because the string "Bad fontid:%d\n" happens to end there.

## src/game/gfx/texstate (us 23C40-24080)

**Purpose.** RDP render-mode switcher. `TexState_Set(mode, ...)` caches the current mode in `.data` `D_800B4408` and
emits othermode/combine commands for mode ids 0x59/0x5B/0x69/0x6B. `TexState_Reset` resets the othermode state and
calls it. No candidates.
```
src/game/gfx/texstate TexState_Reset candidate pad; render-mode setter
```

## src/game/core/sprintf (us 24080-24270)

**Purpose.** A single minimal `sprintf`. It scans for '%', switches on (c - '2') over 0x47 cases (`jtbl_80001570`),
and uses strlen/memcpy/memmove/itoa from `tu_1F3B0`. No candidates.
```
src/game/core/sprintf sprintf candidate pad; sprintf
```

## src/game/core/audio (us 24270-25AE0)

**Purpose.** Audio driver over libmus. It contains:
- the audio thread: create `80023670`, main loop `80023774` (calls 15 libmus functions in `tu_8DA90`)
- the command queue: send `800236F4`
- positional sound effects (`80023D48`, using sqrtf and atan2s for pan)
- an "ambient sound emitter" object (`80024340` spawns an object whose callbacks are `80023FE0`/`80024020`)
- PI DMA (`800244D0`, also used by `tu_1DB90`)
- sound/wave bank loading from cart (`800245A0`/`8002461C`/`8002474C`, songs table `gSongTable`)
- libmus scheduler callbacks (`8002493C`/`800249A8`/`80024A0C` via `.data` table `gMusSchedCallbacks`)
- music/sfx volume fades (`80024AE0`…`80024CC4`)
- per-sound parameter tables `gSfxVolumes0`/`gSfxVolumes1`/`gSfxVolumes2`, accessed through get/set `80024DF4`/`80024E68`

```
src/game/core/audio Audio_Init candidate pad; audio thread/driver over libmus; no cut
```

**Cuts.** None.
- `SoundEmitter_Create`: reject (high). It stores `&SoundEmitter_Remove` and `&SoundEmitter_Update` as object callbacks. Those two have no
  other reference anywhere, so they are static callbacks of this file.
- `Audio_PlayAreaSong`, `PiDmaRead`, `Audio_LoadSong`: reject (high).
  - `800245A0`, `8002461C` and `8002474C` are called only from the thread main `80023774`, which is itself only reachable from `80023670`.
  - .data order also forbids these cuts. `sSfxNextReverb` (used only by `80023774`) lies after `gSongTable`…`gMusSchedCallbacks` (used by
    `800245A0`/`8002461C`), so `80023774` cannot be in an earlier object than the bank loaders.
- `Audio_FadeOut`, `Audio_RestoreSfxVolumeNow`: reject (medium).
  - `80024DF4`/`80024E68` at the TU end are get/set accessors for `gSfxVolumes0`/`gSfxVolumes1`/`gSfxVolumes2`, which are the first .data of
    the TU and are also used by `80023774`/`80023D48`/`80024020`.
  - `80024DA8` shares `.bss` `sSongHandle..88`, referenced only in this TU, with `80023774`.
  - Same subsystem: every function is a wrapper around the `800236F4` command queue.

## src/game/gfx/spritetex (us 25AE0-26130)

**Purpose.** One function, `LoadSpriteTex32(mode, ...)`. It emits texture-load/tile setup display lists for a few
formats and calls the render-mode setter `TexState_Set`. It is called only from `tu_13540`. No candidates.
```
src/game/gfx/spritetex LoadSpriteTex32 candidate pad; texture-load DL helper
```

## src/game/core/rumble (us 26130-26510)

**Purpose.** A second worker thread (priority 5) driven by a periodic `osSetTimer`. The parts are:
- start: `80025530`
- send command: `80025610`
- thread main: `80025690`, which runs a `jtbl_80001800` switch and dispatches to the `tu_1DB90` resource/pak messengers `Rumble_MotorOn`/`Rumble_MotorOff`

```
src/game/core/rumble Rumble_Init candidate pad; timer/worker thread; no cut
```

**Cuts.** None (high). `Rumble_ThreadMain` is referenced only by `80025530`, which takes its address as the thread entry, so it is a static entry
function. Both candidates would separate it from its creator. All three functions share `.bss` `sRumbleCmdRing`…`sRumbleQueue`.

## src/game/world/motion (us 26510-27150)

**Purpose.** Two different math files.
1. Actor/motion helpers that use binary (u16) angles:
   - s16 angle wrap and interpolation (`80025910`/`80025988`)
   - frame-scaled position/velocity integration on object fields 0xFC…0x11C (`800259AC`…`80025A6C`)
   - velocity from a heading via `tu_1B7A0` sin/cos tables (`80025AB4`)
   - countdown timer (`80025B14`), integer pow (`80025B30`)
   - world→screen projection (`80025B68`)
   - direction vector plus yaw/pitch binary angles from point a to point b (`80025C50`)
2. Float 3x3 matrix / vec3 math:
   - rotation about X/Y/Z composed onto a matrix (`80025D30`/`80025DC0`/`80025E50`, using cosf/sinf in radians)
   - identity (`80025EE0`)
   - zero tiny elements (`80025F10`), fabsf (`80025FA8`)
   - matrix·vector (`80025FD0`), matrix·matrix (`80026064`)
   - cross, length, dot, normalize, scale, sub, add (`80026260`…`80026484`)
   - triangle normal (`800264BC`)

```
src/game/world/motion AngleApproach candidate pad; actor motion/angle helpers
src/game/math/vecmath Mtx3_RotateX candidate rodata (0x80001834-0x8000183F zero pad before D_80001840); 3x3 matrix/vec3 math
```

**Cut at `Mtx3_RotateX`: high confidence.** Exactly one of `80025C50`/`80025D30` must start an object, and it is `80025D30`.
- **.rodata.** `D_80001830` (`80025B68`) is followed by 12 zero bytes before `D_80001840` (a float, first used by `80025D30`).
  No 8-byte item explains the pad, so an object starts at rodata 0x80001840. `80025C50` has no .rodata, so either
  candidate fits this constraint alone.
- **Angle units and callees.** `80025C50` works in the integer binary-angle system: it calls `tu_1B7A0`
  `atan2s` (atan2 → `& 0xFFFF`), like `80025910`/`80025988`/`80025AB4`. From `80025D30` on, the code is pure float math
  with cosf/sinf in radians and never calls `tu_1B7A0`.
- **Callers.** `80025D30`/`DC0`/`E50`/`EE0`/`FD0`/`80026064` share one consumer profile: `tu_13540`, which holds the MATRIX.c users, and exactly one call
  each from `tu_1FCA0`'s 3D sprite drawer. `80025C50` is called only by `tu_7A8B0`.
- **No use of the local vector helpers.** `80025C50` gets its distance from `tu_2E080`'s `Vec3_Distance`, not from the local
  sub/length helpers `8002644C`/`800262C8`. If it lived in the vec3 file it would likely use them.

Rejected `ro ok`: `Vec3_AimAngles` (see above). Also `Mtx3_FlushTiny` (low): it would split the rotation builders from the
matrix multiply they call (`80026064`) inside one coherent matrix API, and it has no evidence of its own. Its only caller is `80026064`.

## src/game/gfx/lights (us 27150-272F0)

**Purpose.** One function, `Lights_Set`. It reads the u8 RGB triple tables `gLight1`…`D_800A95D2` (.data, inside the
`gDeltaTicks` frame-globals area) into `.bss` `gAmbientColor`; this is likely colour/light presets. Called from `tu_13540` and `tu_2E080`. No candidates.
```
src/game/gfx/lights Lights_Set candidate pad; colour-table copy
```

## src/game/world/setup (us 272F0-27750)

**Purpose.** Game-state glue:
- per-frame hooks (`800266F0` → `80026718`, which calls `tu_27F10`'s `80028C48`)
- creates object type 1 / 0x47 (`80026748`, `800267EC`)
- draws fog (`80026818`, with `G_SETFOGCOLOR`/`G_MOVEWORD` fog factors from `gFogNear`)
- resets ~40 globals (`800269B8`) and resets the camera/level struct `gDialogVars` (`80026940`)

```
src/game/world/setup Game_Init candidate pad; game-state glue (fog, global reset); no cut
```

Rejected `Game_ResetProgress` (low-medium). It is the partial-reset helper called by its successor `800269B8`, which does the full reset. Both are
"reset globals" code, and there is no .data, string or caller evidence that separates it from the earlier functions.

## src/game/gfx/fade (us 27750-27F10)

**Purpose.** A screen fade/transition state machine. The parts are:
- the state is `.data` `gFadeState` (0…8)
- start-fade request: `80026B50`, using resources 0x68B/0x68C, the music fade `Audio_FadeOut` and sfx 0x85
- reset: `80026DB8`, `80026EE4`
- full-screen fill-rect overlay: `80026E10`
- per-frame update: `80026EFC` with helper `800271D4` (cosf/sinf)

The TU also contains `zlib_YieldHook`, a zlib inflate yield hook.

```
src/game/gfx/fade Fade_Start candidate pad; screen fade state machine
src/game/core/zlib_hook zlib_YieldHook candidate zlib yield hook: called only from infblock/infcodes/inflate/inftrees; osYieldThread
```

**Cut at `zlib_YieldHook`: medium confidence.**
- **Call graph.** Its only callers are four zlib objects (`infblock`, `infcodes`, `inflate`, `inftrees`). No game code calls it, and it
  calls nothing in the fade code.
- **Purpose.** `if (sZlibYield) osYieldThread();`. This is a library hook added to zlib, unrelated to the fade state machine.
- **Data.** Its own `.bss` flag `sZlibYield` is touched by nothing else. It is never written by direct reference, so it is effectively
  always 0.
- **Caveat.** The developers could have put the hook at the end of the fade file (a fade during loading is a plausible
  reason to yield in inflate). .bss gives no strong order evidence (the `sFadeLevel`/`sZlibYield` pair is contiguous, and
  bss pieces are not shown to be 16-aligned). So this is not high confidence.

Rejected `Fade_DrawBlack` (medium). It is drawn only by `80026EFC`, and `80026EFC`/`800271D4` drive the same `gFadeState` states that
`80026B50`/`80026DB8` set. .data does not decide this one: `gFadeState` is a widely shared global, so the fade-start half could
reference it externally.

## src/game/ui/save (us 27F10-2ABE0; PAL 27FD0-2AD60)

**Purpose.** A save/Controller-Pak boot flow and menu. It is a state machine whose handler table is `.data` `sSaveMenuStates` (16 function pointers,
dispatched by `SaveMenu_Create`, which `tu_272F0` calls every frame). It uses the text API of `tu_1FCA0` heavily and the pak functions of `tu_1DB90`.
Its strings are "********", "hercdatafile44", and "HERCULES" (note name).

```
src/game/ui/save SaveMenu_Step candidate pad; save/Controller-Pak state machine (+ PAL region lockout); no cut
```

**Cuts.** None (high). Static helpers with no caller outside this TU span the whole range:
- `SaveMenu_Step`: callers `8002736C`…`80028C48`, plus PAL `RegionCheck_State`
- `Menu_SetItemColor`: `800275AC`…`800294A8`
- `Menu_MoveCursor`: `80027508`…`800294A8`
- `ScrollingBackdrop_Draw`: `800289F0`, `80028B00`
- `Save_ReadFile`: called by `80027700`

The table `sSaveMenuStates` also points into both halves. So `80027340`, `80027700`, `80027A90`, `80027C10`, `80027E80`, `80027F30`,
`80028870` and `800289F0` are all rejected.

**PAL-only `RegionLockout_Draw` / `RegionCheck_State`: they belong to this TU's last (and only) object. This is certain.**
- **.text.** `RegionLockout_Draw` starts at 0x8002A08C, directly after `Save_ReadFile` and not 16-aligned.
- **.rodata.** Its strings `D_pal_800018EC` ("This game is not designed") and `D_pal_80001908` follow `jtbl_800018D8`
  (from `Save_WriteSlot`) directly at a non-16-aligned address. They end exactly at 0x80001920, where `tu_2ABE0`'s rodata begins.
- **.data.** PAL prepends `RegionCheck_State` as entry 0 of this TU's own state table `sSaveMenuStates`. The check runs as the first
  state: if `osTvType != 0` it shows the lockout text, otherwise it advances via the TU-local helper `SaveMenu_Step`.

## src/game/gfx/camera (us 2ABE0-2E080)

**Purpose.** The camera system. It has:
- camera mode handlers, kept in `.data` tables `gCameraModes`/`D_800B4C70`/`D_800B4CD4`/`D_800B4E28`/`D_800B4F0C`
- free/stick cameras `80029FE0`/`8002A230` (stick `gContStickX`/`gContStickY`)
- the main follow camera `8002A440` ("Unknown camera target object!")
- set camera mode `8002B800` (global, 20+ external callers)
- ModifyCamera by sector id (`8002D18C`/`8002D22C`, "couldn't find sector.id:%d", "ModifyCamera idx out of range:%d")
- shared FOV/scale global `gCameraFov`

```
src/game/gfx/camera Camera_UpdateAim candidate pad; camera system; no cut
```

**Cuts.** None.
- `Camera_UpdateFirstPerson`, `Camera_BehindPlayerClear`: reject (medium-high). `80029FE0`/`8002A230` have no references other than the mode table
  `D_800B4CD4`. That table is in this TU's .data and used by `8002D22C`, which marks them as static mode callbacks of the same file.
  They also write the same camera globals (`gPlayer` fields, `gCameraFov`, `gAimPitch`, `gAimGaugePitch`) as the rest. The
  16-aligned `D_80001900`/`D_80001910` arise only because there are exactly four floats per function.
- `Camera_SetMode`: reject (high). `8002C4B4`, which has no external callers, is called from `8002A440` (before the cut). `8002B520`, which has no external callers,
  is called from `8002B1D8` (before) and `8002C4B4` (after).
- `Camera_ResetDefault`: reject (medium). It is a two-line "reset camera to mode 2" wrapper. It sets `gCameraFov` like the mode handlers
  and calls `8002B800`. `D_80001AD0` is 16-aligned only because the preceding string ends there.

---

## Oddities for the coordinator

- **.data ownership near `tu_23C40`.** `tu_23C40`'s first referenced .data label is `D_800B4408`, which is not 16-aligned. If .data pieces
  are 16-aligned, `tu_23C40`'s .data starts at 0x800B4400, so `sPanoramaScrollT` (tu_1FCA0) should be 0x10 bytes, not 0x18.
- **`D_800B4BBC`.** It is referenced only by `tu_27F10` (`WaitButton_State`), but it lies before `tu_27750`'s .data start
  (0x800B4BC0), together with the unreferenced words 0x800B4BA8…0x800B4BB8 (one holds 1). It is a global defined in some object
  from `tu_26130` to `tu_272F0`, possibly a 16-byte .data piece at 0x800B4BB0 belonging to `tu_26510`/`tu_27150`/`tu_272F0`. The owner is unknown.
- **`D_80145EEC`.** In .bss it lies between the `tu_27750` and `tu_2ABE0` runs, but it is referenced only from `tu_0A450`. So it is not a
  per-TU static. This fits a common/global, and it gives no evidence either way for the `800272E0` cut.
- **PAL `tu_2ABE0` start.** In PAL there is no text padding before `tu_2ABE0`, because the PAL-only functions end exactly at 0x8002A160. The start
  is still certain from the other versions' padding and from PAL .rodata.

## Name suggestions (evidence-backed; suggestions only)

| symbol | suggestion | evidence |
|---|---|---|
| `Draw3DSpriteTex32x32x32Max` | `Draw3DSpriteTex32x32x32Max` | its own error string "Draw3DSpriteTex32x32x32Max() no more vtxs" |
| `ModifyCamera` | `ModifyCamera` | its own error string "ModifyCamera idx out of range:%d" |
| `Text_SetFont` | `Text_SetFont` | switches font id 0/1, "Bad fontid:%d\n" |
| `Text_Puts` / `Text_PutsCentered` / `Text_PutInt` | `Text_Puts` / `Text_PutsCentered` / `Text_PutInt` | loop over the char callback `gTextCharFunc`; the centred one subtracts half of `Text_GetWidth` (string width) |
| `gTextCharFunc` | `gTextCharFunc` | char draw callback (`Text_PutChar`) installed by font select |
| `sprintf` | `sprintf` (game-private) | '%' scan plus a switch on conversion chars; uses itoa/strlen |
| `tu_1F3B0` functions | strcmp, strlen, memcpy, strchr, memmove, memset, strcpy, strncpy, strcat, stricmp, strnicmp, strncmp, itoa, ftoa, isprint, isalpha, isdigit, toupper, tolower, strlwr, strupr, atoi, atof (in ROM order `8001E7B0`…`8001EF7C`) | clear behaviour (m2c). Note memcpy/memset return the end pointer, so a project prefix may be preferable to libc names |
| `sDigitChars` | `sDigitChars` | "0123456789ABCDEF" used by itoa/ftoa |
| `ipow` | `ipow` | `r=1; while(n--) r*=b` |
| `WrapAngleS16` | `WrapAngleS16` | sign-extends the low 16 bits |
| `Mtx3_RotateX` / `DC0` / `E50` | `Mtx3_RotateX` / `RotateY` / `RotateZ` | builds the axis rotation and calls the mat·mat `80026064` |
| `Mtx3_Identity`, `80025FA8`, `80025FD0`, `80026064` | `Mtx3_Identity`, `fabsf`, `Mtx3_MulVec`, `Mtx3_Mul` | behaviour |
| `Vec3_Cross`…`800264BC` | `Vec3_Cross`, `Vec3_Length`, `Vec3_Dot`, `Vec3_Normalize`, `Vec3_Scale`, `Vec3_Sub`, `Vec3_Add`, `Vec3_TriNormal` | behaviour |
| `Audio_Init` / `800236F4` / `80023774` | `Audio_Init` / `Audio_SendCmd` / `Audio_ThreadMain` | creates the thread/queue; posts (cmd,arg) to the queue; receive loop that calls libmus |
| `PiDmaRead` | `PiDmaRead` (or `RomCopy`) | chunks of 0x2000 via osInvalDCache + osPiStartDma + osRecvMesg |
| `Rumble_Init` / `80025610` / `80025690` | `Rumble_Init` / `Rumble_SendCmd` / `Rumble_ThreadMain` | thread + osSetTimer + message queue |
| `zlib_YieldHook` | `zlib_YieldHook` | called only by zlib; calls osYieldThread under a flag |
| `gFadeState` | `gFadeState` | fade state 0..8 driven by `80026B50`/`80026EFC` |
| `sSaveMenuStates` | `sSaveMenuStates` (tentative) | the `tu_27F10` state handler table |
| `RegionCheck_State` / `RegionLockout_Draw` | `RegionCheck_State` / `RegionLockout_Draw` | osTvType test; draws "This game is not designed / for use on this system." |

TU file names: there are no `__FILE__` strings in this batch. Descriptive ids, if wanted:
- `tu_1F3B0` → string
- `tu_24080` → sprintf
- `tu_24270` → audio
- `tu_26930` → mtx3/vec3
- `tu_27750` → fade
- `tu_27F10` → save menu / pak
- `tu_2ABE0` → camera
