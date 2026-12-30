// Shared-WASI foundation atomics. The SDK dispatcher remains inline.
#include "foundation/PxAtomic.h"
namespace physx {
void *PxAtomicCompareExchangePointer(volatile void **dest, void *exch, void *comp) {
  volatile void *old = comp;
  __atomic_compare_exchange_n(dest, &old, exch, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  return const_cast<void *>(old);
}
template <class T> T cas(volatile T *dest, T exch, T comp) {
  __atomic_compare_exchange_n(dest, &comp, exch, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  return comp;
}
PxI32 PxAtomicAnd(volatile PxI32 *p, PxI32 v) {
  return __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST);
}
PxI64 PxAtomicAnd(volatile PxI64 *p, PxI64 v) {
  return __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST);
}
PxI32 PxAtomicCompareExchange(volatile PxI32 *p, PxI32 v, PxI32 c) {
  return cas(p, v, c);
}
PxI64 PxAtomicCompareExchange(volatile PxI64 *p, PxI64 v, PxI64 c) {
  return cas(p, v, c);
}
#define PORT_WASI_ATOMIC(T)                                                                                    \
  T PxAtomicIncrement(volatile T *p) {                                                                       \
    return __atomic_add_fetch(p, 1, __ATOMIC_SEQ_CST);                                                       \
  }                                                                                                          \
  T PxAtomicDecrement(volatile T *p) {                                                                       \
    return __atomic_sub_fetch(p, 1, __ATOMIC_SEQ_CST);                                                       \
  }                                                                                                          \
  T PxAtomicAdd(volatile T *p, T v) {                                                                        \
    return __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST);                                                       \
  }                                                                                                          \
  T PxAtomicExchange(volatile T *p, T v) {                                                                   \
    return __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST);                                                      \
  }                                                                                                          \
  T PxAtomicOr(volatile T *p, T v) {                                                                         \
    return __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST);                                                        \
  }                                                                                                          \
  T PxAtomicMax(volatile T *p, T v) {                                                                        \
    T old = __atomic_load_n(p, __ATOMIC_SEQ_CST);                                                            \
    while (old < v && !__atomic_compare_exchange_n(p, &old, v, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) { \
    }                                                                                                        \
    return old < v ? v : old;                                                                                \
  }
PORT_WASI_ATOMIC(PxI32)
PORT_WASI_ATOMIC(PxI64)
#undef PORT_WASI_ATOMIC
} // namespace physx
