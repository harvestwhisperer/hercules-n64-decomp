/* Compiler-identification probe: three short float leaf functions from the game TUs.
 * Run: tools/compare_func.py -t <toolchain> research/compiler/probe_float.c func_80025EE0 func_8002631C func_8002641C */

/* sets a 3x3 matrix to identity; 1.0f comes from a per-TU .rodata literal in the ROM.
 * The ROM stores the off-diagonal zeros column by column, so the source walks columns. */
void func_80025EE0(float m[3][3]) {
    m[0][0] = 1.0f; m[1][0] = 0.0f; m[2][0] = 0.0f;
    m[0][1] = 0.0f; m[1][1] = 1.0f; m[2][1] = 0.0f;
    m[0][2] = 0.0f; m[1][2] = 0.0f; m[2][2] = 1.0f;
}

/* 3-component dot product */
float func_8002631C(float *a, float *b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* out = in * s; returns out */
float *func_8002641C(float *out, float *in, float s) {
    out[0] = s * in[0];
    out[1] = s * in[1];
    out[2] = s * in[2];
    return out;
}
