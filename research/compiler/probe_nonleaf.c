/* Compiler-identification probe: non-leaf game functions (prologue/epilogue, delay-slot fill).
 * Run: tools/compare_func.py -t <toolchain> research/compiler/probe_nonleaf.c Game_Init ModelActor_Destroy WarpFx_Create */

void Memory_Init(void);
void Game_CreateBaseObjects(void);
void free(void *);
void ska_anim_free(void *);
void Obj_Free(void *);
void WarpFx_CreateLayer(void *, int);

void Game_Init(void) {
    Memory_Init();
    Game_CreateBaseObjects();
}

void ModelActor_Destroy(char *obj) {
    free(*(void **)(obj + 0x188));
    ska_anim_free(*(void **)(obj + 0x178));
    free(*(void **)(obj + 0x178));
    Obj_Free(obj);
}

void WarpFx_Create(void *arg0) {
    WarpFx_CreateLayer(arg0, 0x73);
    WarpFx_CreateLayer(arg0, 0x74);
    WarpFx_CreateLayer(arg0, 0x75);
    WarpFx_CreateLayer(arg0, 0x76);
}
