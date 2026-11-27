# zlib 1.0.8 (altered)

The inflate side of zlib 1.0.8 (Jean-loup Gailly and Mark Adler; licence in `src/zlib.h`), as
Hercules links it: the nine objects `uncompr`, `inflate`, `adler32`, `infblock`, `infcodes`,
`inftrees`, `infutil`, `inffast`, `zutil`, plus the headers they include.

**This is an altered version.** Hercules adds ten calls to the game function `zlib_YieldHook`
(declared in `src/zutil.h`) in `inflate.c`, `infblock.c`, `infcodes.c` and `inftrees.c`; the
change is `research/zlib/hercules-vs-1.0.8.patch`. Otherwise the files are the 1.0.8 release
(https://zlib.net/fossils/zlib-1.0.8.tar.gz).

`include/` holds stand-ins for the four libc headers zlib includes. Compiled like the game's C,
every object matches the ROM (`docs/compiler.md`).
