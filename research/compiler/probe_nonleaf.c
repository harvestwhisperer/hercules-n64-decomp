/* Compiler-identification probe: non-leaf game functions (prologue/epilogue, delay-slot fill).
 * Run: tools/compare_func.py -t <toolchain> research/compiler/probe_nonleaf.c func_800266F0 ModelActor_Destroy func_8007CFC8 */

void func_80011120(void);
void func_80026718(void);
void free(void *);
void ska_anim_free(void *);
void Obj_Free(void *);
void func_8007CE1C(void *, int);

void func_800266F0(void) {
    func_80011120();
    func_80026718();
}

void ModelActor_Destroy(char *obj) {
    free(*(void **)(obj + 0x188));
    ska_anim_free(*(void **)(obj + 0x178));
    free(*(void **)(obj + 0x178));
    Obj_Free(obj);
}

void func_8007CFC8(void *arg0) {
    func_8007CE1C(arg0, 0x73);
    func_8007CE1C(arg0, 0x74);
    func_8007CE1C(arg0, 0x75);
    func_8007CE1C(arg0, 0x76);
}
