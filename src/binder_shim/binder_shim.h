#pragma once

namespace ls {

// Minimal Binder IPC shim (Phase 1 scaffold). Phase 1 only needs the
// service-thread skeleton; real binder transactions arrive with Phase 3.
namespace binder {

constexpr int kStatusOk = 0;

// UNVERIFIED: binder transaction semantics on a non-Android host.
int transact(int service, int what);

void serve(int fd);

}  // namespace binder

}  // namespace ls
