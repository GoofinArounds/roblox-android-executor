// Phase 1 - stub: libOpenSLES.so (Android framework gap shim).
// UNVERIFIED: minimal stand-in of the OpenSL ES surface used by
//   libroblox.so; live validation pending.

#include <stdio.h>

struct SLEngineStruct;
typedef struct SLEngineStruct SLEngine;
struct SLObjectStruct;
typedef struct SLObjectStruct* SLObject;

extern "C" SLObject slCreateEngine(SLEngine* engine) {
    fprintf(stderr, "[stub] libOpenSLES: slCreateEngine called\n");
    return nullptr;
}
