#include "foundation/PxSList.h"
#include <pthread.h>
namespace physx {
namespace {
struct SList {
  PxSListEntry *head;
};
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
SList *get(PxSListImpl *p) {
  return reinterpret_cast<SList *>(p);
}
} // namespace
PxSListImpl::PxSListImpl() {
  get(this)->head = nullptr;
}
PxSListImpl::~PxSListImpl() {}
void PxSListImpl::push(PxSListEntry *entry) {
  pthread_mutex_lock(&lock);
  entry->mNext = get(this)->head;
  get(this)->head = entry;
  pthread_mutex_unlock(&lock);
}
PxSListEntry *PxSListImpl::pop() {
  pthread_mutex_lock(&lock);
  auto *value = get(this)->head;
  if (value)
    get(this)->head = value->mNext;
  pthread_mutex_unlock(&lock);
  return value;
}
PxSListEntry *PxSListImpl::flush() {
  pthread_mutex_lock(&lock);
  auto *value = get(this)->head;
  get(this)->head = nullptr;
  pthread_mutex_unlock(&lock);
  return value;
}
uint32_t PxSListImpl::getSize() {
  return sizeof(SList);
}
} // namespace physx
