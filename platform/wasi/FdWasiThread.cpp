// The WASI reactor has exactly one thread. Its identity, sleeping and thread-local storage work; starting
// another thread does not exist here and fails loudly (the host never asks: tasks run inline).
#include "foundation/PxThread.h"
#include "FdWasiPlatform.h"
#include <time.h>

namespace physx {
namespace {
struct ThreadImpl {
  PxThreadImpl::ExecuteFn fn;
  void *arg;
  const char *name;
  bool quit;
};
ThreadImpl *getThread(PxThreadImpl *impl) {
  return reinterpret_cast<ThreadImpl *>(impl);
}

constexpr PxU32 kTlsSlots = 64;
void *gTls[kTlsSlots];
bool gTlsUsed[kTlsSlots];
} // namespace

uint32_t PxThreadImpl::getSize() {
  return sizeof(ThreadImpl);
}
PxThreadImpl::Id PxThreadImpl::getId() {
  return Id(1);
}
PxThreadImpl::PxThreadImpl() {
  getThread(this)->fn = NULL;
  getThread(this)->arg = NULL;
  getThread(this)->name = "";
  getThread(this)->quit = false;
}
PxThreadImpl::PxThreadImpl(ExecuteFn, void *, const char *) {
  wasi::unsupported("starting a thread");
}
PxThreadImpl::~PxThreadImpl() {}
void PxThreadImpl::start(uint32_t, PxRunnable *) {
  wasi::unsupported("starting a thread");
}
void PxThreadImpl::signalQuit() {
  getThread(this)->quit = true;
}
bool PxThreadImpl::waitForQuit() {
  return false;
} // never started
bool PxThreadImpl::quitIsSignalled() {
  return getThread(this)->quit;
}
void PxThreadImpl::quit() {
  wasi::unsupported("quitting a worker thread");
}
void PxThreadImpl::kill() {}
void PxThreadImpl::sleep(uint32_t ms) {
  timespec t{time_t(ms / 1000), long(ms % 1000) * 1000000L};
  nanosleep(&t, NULL);
}
void PxThreadImpl::yield() {}
void PxThreadImpl::yieldProcessor() {}
uint32_t PxThreadImpl::setAffinityMask(uint32_t) {
  return 0;
}
void PxThreadImpl::setName(const char *name) {
  getThread(this)->name = name;
}
void PxThreadImpl::setPriority(PxThreadPriority::Enum) {}
PxThreadPriority::Enum PxThreadImpl::getPriority(Id) {
  return PxThreadPriority::eNORMAL;
}
uint32_t PxThreadImpl::getNbPhysicalCores() {
  return 1;
}
PxU32 PxThreadImpl::getDefaultStackSize() {
  return 1 << 20;
}

PxU32 PxTlsAlloc() {
  for (PxU32 i = 0; i < kTlsSlots; ++i)
    if (!gTlsUsed[i]) {
      gTlsUsed[i] = true;
      gTls[i] = NULL;
      return i;
    }
  wasi::unsupported("more than 64 thread-local slots");
}
void PxTlsFree(PxU32 index) {
  gTlsUsed[index] = false;
}
void *PxTlsGet(PxU32 index) {
  return gTls[index];
}
size_t PxTlsGetValue(PxU32 index) {
  return reinterpret_cast<size_t>(gTls[index]);
}
PxU32 PxTlsSet(PxU32 index, void *value) {
  gTls[index] = value;
  return 1;
}
PxU32 PxTlsSetValue(PxU32 index, size_t value) {
  gTls[index] = reinterpret_cast<void *>(value);
  return 1;
}

} // namespace physx
