# lib/libmus block .text TUs: <tu> <first function> <status> <evidence>
# libmus pieces are called only from libmus; zlib files from strings, call pattern and function counts.
src/tu_8DA70 func_8008CE70 candidate start; one unreferenced function, no callers
lib/libmus/src/player Fstop coarse pad; libmus command handlers (Fstop/Fwave) and player; holds more objects
lib/libmus/src/player_fx func_800904B0 candidate pad; called only from libmus
lib/libmus/src/aud_dma func_80090DB0 candidate pad; called only from libmus
lib/libmus/src/aud_thread func_800913E0 candidate pad; called only from libmus
lib/libmus/src/aud_samples func_800916A0 candidate pad; called only from libmus
lib/libmus/src/lib_memory func_80091760 candidate pad; called only from libmus
lib/zlib/src/uncompr func_800918B0 lib pad; uncompress(): inflateInit_ with "1.0.8", inflate, inflateEnd x2
lib/zlib/src/inflate func_80091960 lib inflate() error strings; called by uncompress (inflateInit_, inflate, inflateEnd)
lib/zlib/src/adler32 func_800923F0 lib pad; NMAX 5552
lib/zlib/src/infblock func_800925E0 lib pad; inflate_blocks strings
lib/zlib/src/infcodes func_80093490 lib pad; inflate_codes strings
lib/zlib/src/inftrees func_80093D50 lib huft_build then inflate_trees_bits/dynamic strings
lib/zlib/src/infutil func_800948A0 lib pad; inflate_flush (no strings)
lib/zlib/src/inffast func_80094A40 lib inflate_fast strings
lib/zlib/src/zutil func_80094DE0 lib pad; zlibVersion returns "1.0.8", then zError/zcalloc/zcfree
