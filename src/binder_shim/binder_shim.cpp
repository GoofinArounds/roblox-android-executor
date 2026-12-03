#include "binder_shim.h"

namespace ls {
namespace binder {

int transact(int, int) {
    // UNVERIFIED: minimal Binder IPC scaffold; no real binder driver on host.
    return kStatusOk;
}

void serve(int) {
    // UNVERIFIED: binder thread loop placeholder.
}

}  // namespace binder
}  // namespace ls
