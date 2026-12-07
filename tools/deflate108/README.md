# zlib 1.0.8 deflate (host tool)

The deflate side of zlib 1.0.8 (Jean-loup Gailly and Mark Adler; licence in `zlib.h`), unchanged
from the release (https://zlib.net/fossils/zlib-1.0.8.tar.gz): `deflate.c`, `trees.c`,
`adler32.c`, `zutil.c` and their headers. `main.c` is ours: `deflate108 LEVEL IN OUT [IN OUT ...]`.

The Makefile builds it as `build/tools/deflate108` for `libherc.rsc_pack`, which compresses the
resource archive with it: 1.0.8 is the version the archive was compressed with (the game links
the inflate side of the same release, `lib/zlib`), and later versions no longer end a block early
in `_tr_tally`, so they write different streams for some resources (`docs/assets.md`).
