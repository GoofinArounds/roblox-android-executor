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
        "",
        "No published pattern for 2.748.1527. Planned static method: walk the "
        "__start_ls_rbx_dyninit2/3/5/6 constructor tables, decode each 8-byte "
        "ctor pointer, and identify the ctor that stores a vtable pointer into "
        "BSS. That decode is Phase 2b work; no byte pattern is invented here.",
    });

    v.push_back({
        "datamodel",
        "",
        "No published pattern for 2.748.1527. DataModel is reached by pointer "
        "chain from the Task Scheduler singleton, so it is blocked behind "
        "task_scheduler. No byte pattern is invented here.",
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
