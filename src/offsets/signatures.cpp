// Phase 2a: signature registry.
//
// RULE (phase spec): do NOT invent pattern bytes. A pattern is only populated
// when a published rbxoffsets.com entry for this build (or a documented
// near-build) exists. For 2.748.1527 there is no such entry in reach, so every
// pattern is left empty and reported as UNVERIFIED. The scanner skips empty
// patterns cleanly and the manifest records found_at: null with a note; that is
// the sanctioned Phase 2a outcome and becomes Phase 2b input.
#include "offsets.h"

namespace rbx::offsets {

std::vector<SignatureDef> known_signatures() {
    std::vector<SignatureDef> v;

    v.push_back({
        "luau_load",
        "0f b6 45 a0 83 f8 1b 0f 84 ?? ?? ?? ?? 83 f8 03",
        "Phase 2b: Luau bytecode-magic dispatcher found via manual objdump. "
        "Checks input first byte against 0x1b (Luau bytecode ESC marker), "
        "branches to bytecode handler on match, else checks source marker 0x03. "
        "Two matches at 0x224d5b8 and 0x224d7f6, both branch to internal loader 0x2255af7. "
        "Not decompiled (Ghidra was blocked during this phase).",
    });

    v.push_back({
        "task_scheduler",
        "55 48 89 e5 53 50 89 fb 8a 05 ?? ?? ?? ?? 84 c0 74 ?? 8a 05 ?? ?? ?? ?? 84 c0 74 ?? 83 fb 03",
        "Phase 2b: TaskScheduler singleton accessor. Reads flags at 0x73defe0/0x73df248, cmp ebx,3, cmove selects singleton at 0x73ded80 (or alt at 0x73defe8 when arg1==3). Single unique match at 0x20e7782.",
    });

    // PROVISIONAL: pattern unique, identity unconfirmed (see manifest notes)
    v.push_back({
        "datamodel",
        "49 89 c7 bf 28 00 00 00 e8 ?? ?? ?? ?? 48 8d 0d ?? ?? ?? ?? 48 89 08 48 8d 0d ?? ?? ?? ?? 48 89 48 08 31 c9 48 89 48 10 48 8d 15 ?? ?? ?? ?? 48 89 50 18 48 89 48 20 4c 8d 85 ?? ?? ?? ?? 49 89 00 48 89 0c 24 48 8d 3d ?? ?? ?? ?? 48 8d 15 ?? ?? ?? ?? 48 8d 0d ?? ?? ?? ?? 4c 8d 8d ?? ?? ?? ?? 4c 89 fe e8 ?? ?? ?? ?? 48 8b bd 30 fe ff ff 48 c7 85 30 fe ff ff 00 00 00 00 48 85 ff",
        "Phase 2b: DataModel-like object constructor. Allocates 0x28 bytes, stores vtable at +0, stores \"Workspace.\" string pointer at +0x18. Single unique match at 0x1f3864c.",
    });

    v.push_back({
        "lua_state_marker",
        "",
        "No published pattern for 2.748.1527. The lua_State assignment marker "
        "is identified relative to luau_load once that is located. No byte "
        "pattern is invented here.",
    });

    return v;
}

} // namespace rbx::offsets
