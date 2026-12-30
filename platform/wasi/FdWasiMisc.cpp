// Console output and floating-point environment. WebAssembly has no FP exception traps or control word to
// guard: its float semantics are fixed (round-to-nearest, no traps), so the guards have nothing to change.
#include "foundation/PxFPU.h"
#include "foundation/PxString.h"
#include <stdio.h>

namespace physx {

void PxPrintString(const char *str) {
  fputs(str, stderr), fputc('\n', stderr);
}

PxFPUGuard::PxFPUGuard() {}
PxFPUGuard::~PxFPUGuard() {}
PX_FOUNDATION_API void PxEnableFPExceptions() {}
PX_FOUNDATION_API void PxDisableFPExceptions() {}

} // namespace physx
