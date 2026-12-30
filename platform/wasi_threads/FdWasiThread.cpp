// Shared-WASI thread identity/TLS. SDK tasks remain inline; only the C++ host executor creates workers.
#include "foundation/PxThread.h"
#include "../wasi/FdWasiPlatform.h"
#include <pthread.h>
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

} // namespace

uint32_t PxThreadImpl::getSize() {
  return sizeof(ThreadImpl);
}
PxThreadImpl::Id PxThreadImpl::getId() {
  return reinterpret_cast<Id>(pthread_self());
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
  pthread_key_t key;
  if (pthread_key_create(&key, nullptr))
    wasi::unsupported("allocating a TLS key");
  return key;
}
void PxTlsFree(PxU32 key) {
  pthread_key_delete(key);
}
void *PxTlsGet(PxU32 key) {
  return pthread_getspecific(key);
}
size_t PxTlsGetValue(PxU32 key) {
  return reinterpret_cast<size_t>(pthread_getspecific(key));
}
PxU32 PxTlsSet(PxU32 key, void *value) {
  return pthread_setspecific(key, value) == 0;
}
PxU32 PxTlsSetValue(PxU32 key, size_t value) {
  return PxTlsSet(key, reinterpret_cast<void *>(value));
}
} // namespace physx
