// An event with single-thread semantics: waiting returns at once when it is set; waiting forever on an
// unset event could only be ended by another thread, so it is reported as a deadlock. A timed wait on an
// unset event elapses without it being set and returns false.
#include "foundation/PxSync.h"
#include "FdWasiPlatform.h"

namespace physx {
namespace {
struct SyncImpl {
  bool set;
};
SyncImpl *getSync(PxSyncImpl *impl) {
  return reinterpret_cast<SyncImpl *>(impl);
}
} // namespace

uint32_t PxSyncImpl::getSize() {
  return sizeof(SyncImpl);
}
PxSyncImpl::PxSyncImpl() {
  getSync(this)->set = false;
}
PxSyncImpl::~PxSyncImpl() {}
void PxSyncImpl::reset() {
  getSync(this)->set = false;
}
void PxSyncImpl::set() {
  getSync(this)->set = true;
}
bool PxSyncImpl::wait(uint32_t ms) {
  if (getSync(this)->set)
    return true;
  if (ms == uint32_t(-1))
    wasi::unsupported("waiting without a timeout on an event that is not set (deadlock)");
  return false;
}

} // namespace physx
