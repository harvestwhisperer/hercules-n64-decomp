/* deflate108 LEVEL IN OUT [IN OUT ...]: compress each IN to OUT as a zlib stream with zlib 1.0.8's
 * deflate (default memLevel and window), which the resource archive was built with. Modern zlib
 * differs: it no longer ends a block early when one looks compressible (_tr_tally in trees.c). */
#include <stdio.h>
#include <stdlib.h>
#include "zlib.h"

static unsigned char *slurp(const char *path, unsigned long *len) {
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
    if (f == NULL) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc(*len + 1);
    if (fread(buf, 1, *len, f) != *len) { perror(path); exit(1); }
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    int level, i;
    if (argc < 4 || (argc - 2) % 2 != 0) {
        fprintf(stderr, "usage: %s LEVEL IN OUT [IN OUT ...]\n", argv[0]);
        return 2;
    }
    level = atoi(argv[1]);
    for (i = 2; i < argc; i += 2) {
        unsigned long len, cap;
        unsigned char *in = slurp(argv[i], &len), *out;
        z_stream s = {0};
        FILE *f;
        cap = len + len / 1000 + 64;
        out = malloc(cap);
        if (deflateInit(&s, level) != Z_OK) return 1;
        s.next_in = in;
        s.avail_in = len;
        s.next_out = out;
        s.avail_out = cap;
        if (deflate(&s, Z_FINISH) != Z_STREAM_END) { fprintf(stderr, "%s: deflate failed\n", argv[i]); return 1; }
        f = fopen(argv[i + 1], "wb");
        if (f == NULL || fwrite(out, 1, s.total_out, f) != s.total_out) { perror(argv[i + 1]); return 1; }
        fclose(f);
        deflateEnd(&s);
        free(in);
        free(out);
    }
    return 0;
}
