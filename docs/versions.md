# Versions

| id | file | sha1 | notes |
|---|---|---|---|
| `us` | `baserom.z64` | `5c3c4345be505763fc51a9e3713f5787e4044646` | US retail (`NHCE`), 16 MB |
| `p1999` | `prototype-1999.z64` | `be4b9ea4c81b1555d1099fb4815409e56d09368e` | prototype dump labelled 1999, 32 MB |
| `p2000` | `prototype-2000.z64` | `f00eca97139ba1df4b1ca97c69e2cd5c6960f4a3` | prototype dump labelled 2000, 24 MB; header name/ID blank |

The year labels come from the dump file names; no build date strings exist in any ROM.

## How they relate

**p1999 vs us** — same main-segment layout to the byte. Within `.text` only 164 words differ,
all resource-ID immediates that are 2 lower in p1999 (e.g. `0x808` vs `0x80A`); the resource
archive has 2,196 entries vs 2,198. Audio is much larger (13 bank headers, ~28 MB of data).

**p2000 vs us** — same code and library object list, shifted: `.rodata` +0x10, `.text` from
the first game function onward +0x140 (libultra symbols all at exactly +0x140); `.bss` start
+0x140, size unchanged. Resource IDs match p1999 (2 lower than us). Main-segment strings are
nearly identical; the bytes around the level-select/menu strings differ (likely layout fields),
and p2000 alone contains `pPMap`.

**Working chronology hypothesis: p2000 → p1999 → us.** p1999 shares p2000's resource IDs but
retail's code layout, so retail looks like p1999 plus two resources. This is a hypothesis,
not an established fact: confirm with function-level diffs before relying on it (and do not
encode ordering in `#if` comparisons until then).

## Tracking differences

- Function/TU presence and addresses per version: `atlas/symbols.csv`, `atlas/tus.csv`
  (blank address = absent in that version).
- Implementation differences: `#if` blocks in `src/` (see CLAUDE.md) plus a short entry in
  `docs/version_diffs.md` (create it with the first real difference).
