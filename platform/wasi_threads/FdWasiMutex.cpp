// Real locks for shared-WASI phase ownership; no SDK task pool is enabled.
#include "foundation/PxMutex.h"
#include "foundation/PxUserAllocated.h"
#include <pthread.h>
#include <cstdlib>
namespace physx {
namespace {
struct Mutex {
  pthread_mutex_t value;
};
Mutex *get(PxMutexImpl *p) {
  return reinterpret_cast<Mutex *>(p);
}
void checked(int status) {
  if (status)
    std::abort();
}
} // namespace
PxMutexImpl::PxMutexImpl() {
  pthread_mutexattr_t a;
  checked(pthread_mutexattr_init(&a));
  checked(pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE));
  checked(pthread_mutex_init(&get(this)->value, &a));
  checked(pthread_mutexattr_destroy(&a));
}
PxMutexImpl::~PxMutexImpl() {
  checked(pthread_mutex_destroy(&get(this)->value));
}
void PxMutexImpl::lock() {
  checked(pthread_mutex_lock(&get(this)->value));
}
bool PxMutexImpl::trylock() {
  return pthread_mutex_trylock(&get(this)->value) == 0;
}
void PxMutexImpl::unlock() {
  checked(pthread_mutex_unlock(&get(this)->value));
}
uint32_t PxMutexImpl::getSize() {
  return sizeof(Mutex);
}
class ReadWriteLockImpl {
public:
  pthread_rwlock_t value;
};
PxReadWriteLock::PxReadWriteLock() {
  mImpl = reinterpret_cast<ReadWriteLockImpl *>(PX_ALLOC(sizeof(ReadWriteLockImpl), "ReadWriteLockImpl"));
  checked(pthread_rwlock_init(&mImpl->value, nullptr));
}
PxReadWriteLock::~PxReadWriteLock() {
  checked(pthread_rwlock_destroy(&mImpl->value));
  PX_FREE(mImpl);
}
void PxReadWriteLock::lockReader(bool) {
  checked(pthread_rwlock_rdlock(&mImpl->value));
}
void PxReadWriteLock::lockWriter() {
  checked(pthread_rwlock_wrlock(&mImpl->value));
}
void PxReadWriteLock::unlockReader() {
  checked(pthread_rwlock_unlock(&mImpl->value));
}
void PxReadWriteLock::unlockWriter() {
  checked(pthread_rwlock_unlock(&mImpl->value));
}
} // namespace physx
