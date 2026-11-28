# src/game/core/memory — MEMORY.c (display list buffers, dynamic vertex stack)

File name from `"D:/Dev/Hercules/MEMORY.c"` in `DynVtx_Commit`.

- `Memory_Init`: mallocs two 0x18000-byte buffers (`gDisplayListBuffers[2]`, the frame display lists taken
  by `Gfx_BeginFrame`), their ends less 1000 bytes in `gDisplayListLimits[2]` (the list limit), then
  `Resource_Init`. Called from `tu_272F0`.
- Dynamic vertex stack `gDynVtx` (`Vtx[0x400]`, two halves of 0x200, one per display list
  buffer): `gDynVtxTop` top, `gDynVtxFrameBase` top at frame start. `DynVtx_Begin(n)` returns the top if
  `n` more fit ("USING TOO MANY VERTICIES"), callers fill the vertices and `DynVtx_Commit(n)`
  advances the top ("Dynamic Vertex stack overrun"); draw2d/tu_13540 print "no more vtxs.
  Used:(%d)" with `top - frame start`.
- `Memory_BeginFrame(buffer)`: per-frame reset from `Gfx_BeginFrame` (rot_num, vertex stack half, and
  `D_800A86C0`, `D_800C81C0/4`, `D_800CC1EC..F4`, `D_800CCB70..78`, which nothing else reads).
- Proposed (tentative): `DynVtx_Begin`, `DynVtx_Commit`, `Memory_Init`, `Memory_BeginFrame`,
  `gDynVtx`, `gDynVtxTop`, `gDynVtxFrameBase`, `gDisplayListBuffers`, `gDisplayListLimits`.
