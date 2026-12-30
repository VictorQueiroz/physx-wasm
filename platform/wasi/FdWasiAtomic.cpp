// Single-threaded WASI: the atomic operations are the plain operations they would be without contention.
#include "foundation/PxAtomic.h"

namespace physx {

void *PxAtomicCompareExchangePointer(volatile void **dest, void *exch, void *comp) {
  void *old = const_cast<void *>(*dest);
  if (old == comp)
    *dest = exch;
  return old;
}
template <typename T> static T cas(volatile T *dest, T exch, T comp) {
  T old = *dest;
  if (old == comp)
    *dest = exch;
  return old;
}
PxI32 PxAtomicCompareExchange(volatile PxI32 *dest, PxI32 exch, PxI32 comp) {
  return cas(dest, exch, comp);
}
PxI64 PxAtomicCompareExchange(volatile PxI64 *dest, PxI64 exch, PxI64 comp) {
  return cas(dest, exch, comp);
}
PxI32 PxAtomicIncrement(volatile PxI32 *val) {
  return *val = *val + 1;
}
PxI64 PxAtomicIncrement(volatile PxI64 *val) {
  return *val = *val + 1;
}
PxI32 PxAtomicDecrement(volatile PxI32 *val) {
  return *val = *val - 1;
}
PxI64 PxAtomicDecrement(volatile PxI64 *val) {
  return *val = *val - 1;
}
PxI32 PxAtomicAdd(volatile PxI32 *val, PxI32 delta) {
  return *val = *val + delta;
}
PxI64 PxAtomicAdd(volatile PxI64 *val, PxI64 delta) {
  return *val = *val + delta;
}
PxI32 PxAtomicMax(volatile PxI32 *val, PxI32 val2) {
  return *val = *val > val2 ? *val : val2;
}
PxI64 PxAtomicMax(volatile PxI64 *val, PxI64 val2) {
  return *val = *val > val2 ? *val : val2;
}
PxI32 PxAtomicExchange(volatile PxI32 *val, PxI32 val2) {
  PxI32 old = *val;
  *val = val2;
  return old;
}
PxI64 PxAtomicExchange(volatile PxI64 *val, PxI64 val2) {
  PxI64 old = *val;
  *val = val2;
  return old;
}
PxI32 PxAtomicOr(volatile PxI32 *val, PxI32 mask) {
  PxI32 old = *val;
  *val = old | mask;
  return old;
}
PxI64 PxAtomicOr(volatile PxI64 *val, PxI64 mask) {
  PxI64 old = *val;
  *val = old | mask;
  return old;
}
PxI32 PxAtomicAnd(volatile PxI32 *val, PxI32 mask) {
  PxI32 old = *val;
  *val = old & mask;
  return old;
}
PxI64 PxAtomicAnd(volatile PxI64 *val, PxI64 mask) {
  PxI64 old = *val;
  *val = old & mask;
  return old;
}

} // namespace physx
