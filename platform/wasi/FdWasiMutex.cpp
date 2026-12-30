// Recursive mutex and reader/writer lock with single-thread semantics: the only thread can always take a
// lock it may take, and a request that could only be granted by another thread releasing it is a deadlock,
// reported as such.
#include "foundation/PxAssert.h"
#include "foundation/PxMutex.h"
#include "foundation/PxUserAllocated.h"
#include "FdWasiPlatform.h"

namespace physx {
namespace {
struct MutexWasiImpl {
  PxU32 depth;
};
MutexWasiImpl *getMutex(PxMutexImpl *impl) {
  return reinterpret_cast<MutexWasiImpl *>(impl);
}
} // namespace

PxMutexImpl::PxMutexImpl() {
  getMutex(this)->depth = 0;
}
PxMutexImpl::~PxMutexImpl() {
  PX_ASSERT(getMutex(this)->depth == 0);
}
void PxMutexImpl::lock() {
  ++getMutex(this)->depth;
}
bool PxMutexImpl::trylock() {
  ++getMutex(this)->depth;
  return true;
}
void PxMutexImpl::unlock() {
  if (getMutex(this)->depth == 0)
    wasi::unsupported("unlocking a mutex that is not held");
  --getMutex(this)->depth;
}
uint32_t PxMutexImpl::getSize() {
  return sizeof(MutexWasiImpl);
}

class ReadWriteLockImpl {
public:
  PxU32 readers;
  PxU32 writers;
};

PxReadWriteLock::PxReadWriteLock() {
  mImpl = reinterpret_cast<ReadWriteLockImpl *>(PX_ALLOC(sizeof(ReadWriteLockImpl), "ReadWriteLockImpl"));
  mImpl->readers = 0;
  mImpl->writers = 0;
}
PxReadWriteLock::~PxReadWriteLock() {
  PX_FREE(mImpl);
}
void PxReadWriteLock::lockReader(bool) {
  ++mImpl->readers;
}
void PxReadWriteLock::lockWriter() {
  // Upstream spins until readers leave; with one thread nobody else could release them.
  if (mImpl->readers)
    wasi::unsupported("taking a writer lock while a reader lock is held (deadlock)");
  ++mImpl->writers;
}
void PxReadWriteLock::unlockReader() {
  --mImpl->readers;
}
void PxReadWriteLock::unlockWriter() {
  --mImpl->writers;
}

} // namespace physx
