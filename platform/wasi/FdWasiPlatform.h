// WASI (wasm32-wasip1, single-threaded reactor) foundation layer for the PhysX SDK. The host calls PhysX
// from one thread and dispatches tasks inline (port_physx_dispatcher.h), so locks have single-thread
// semantics, and anything that could only complete with another thread fails loudly instead of returning a
// fabricated success.
#pragma once
#include <stdio.h>
#include <stdlib.h>

namespace physx {
namespace wasi {
[[noreturn]] inline void unsupported(const char *what) {
  fprintf(stderr, "PhysX/WASI: %s is not available in the single-threaded WASI build\n", what);
  abort();
}
} // namespace wasi
} // namespace physx
