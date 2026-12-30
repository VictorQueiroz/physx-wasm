#include "foundation/PxSync.h"
#include <pthread.h>
#include <time.h>
#include <cstdlib>
#include <cerrno>
namespace physx {
namespace {
struct Sync {
  pthread_mutex_t lock;
  pthread_cond_t changed;
  bool set;
};
Sync *get(PxSyncImpl *p) {
  return reinterpret_cast<Sync *>(p);
}
void checked(int s) {
  if (s)
    std::abort();
}
} // namespace
uint32_t PxSyncImpl::getSize() {
  return sizeof(Sync);
}
PxSyncImpl::PxSyncImpl() {
  auto &s = *get(this);
  checked(pthread_mutex_init(&s.lock, nullptr));
  checked(pthread_cond_init(&s.changed, nullptr));
  s.set = false;
}
PxSyncImpl::~PxSyncImpl() {
  auto &s = *get(this);
  checked(pthread_cond_destroy(&s.changed));
  checked(pthread_mutex_destroy(&s.lock));
}
void PxSyncImpl::reset() {
  auto &s = *get(this);
  checked(pthread_mutex_lock(&s.lock));
  s.set = false;
  checked(pthread_mutex_unlock(&s.lock));
}
void PxSyncImpl::set() {
  auto &s = *get(this);
  checked(pthread_mutex_lock(&s.lock));
  s.set = true;
  checked(pthread_cond_broadcast(&s.changed));
  checked(pthread_mutex_unlock(&s.lock));
}
bool PxSyncImpl::wait(uint32_t ms) {
  auto &s = *get(this);
  checked(pthread_mutex_lock(&s.lock));
  timespec until{};
  if (ms != uint32_t(-1)) {
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += ms / 1000;
    until.tv_nsec += long(ms % 1000) * 1000000;
    until.tv_sec += until.tv_nsec / 1000000000;
    until.tv_nsec %= 1000000000;
  }
  while (!s.set) {
    const int result = ms == uint32_t(-1) ? pthread_cond_wait(&s.changed, &s.lock)
                                          : pthread_cond_timedwait(&s.changed, &s.lock, &until);
    if (result == ETIMEDOUT)
      break;
    checked(result);
  }
  const bool set = s.set;
  checked(pthread_mutex_unlock(&s.lock));
  return set;
}
} // namespace physx
