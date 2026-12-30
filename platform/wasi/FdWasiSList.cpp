// Intrusive LIFO list; single-threaded, so no lock.
#include "foundation/PxSList.h"

namespace physx {
namespace {
struct SListDetail {
  PxSListEntry *head;
};
template <typename T> SListDetail *getDetail(T *impl) {
  return reinterpret_cast<SListDetail *>(impl);
}
} // namespace

PxSListImpl::PxSListImpl() {
  getDetail(this)->head = NULL;
}
PxSListImpl::~PxSListImpl() {}
void PxSListImpl::push(PxSListEntry *entry) {
  entry->mNext = getDetail(this)->head;
  getDetail(this)->head = entry;
}
PxSListEntry *PxSListImpl::pop() {
  PxSListEntry *result = getDetail(this)->head;
  if (result)
    getDetail(this)->head = result->mNext;
  return result;
}
PxSListEntry *PxSListImpl::flush() {
  PxSListEntry *result = getDetail(this)->head;
  getDetail(this)->head = NULL;
  return result;
}
uint32_t PxSListImpl::getSize() {
  return sizeof(SListDetail);
}

} // namespace physx
