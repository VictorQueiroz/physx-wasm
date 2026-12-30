// Monotonic time from WASI clock_time_get (CLOCK_MONOTONIC), in nanoseconds.
#include "foundation/PxTime.h"
#include <time.h>

namespace physx {

static const PxCounterFrequencyToTensOfNanos gCounterFreq = PxTime::getCounterFrequency();
const PxCounterFrequencyToTensOfNanos &PxTime::getBootCounterFrequency() {
  return gCounterFreq;
}
static PxTime::Second getTimeSeconds() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return double(t.tv_sec) + double(t.tv_nsec) * 1e-9;
}
PxTime::PxTime() {
  mLastTime = getTimeSeconds();
}
PxTime::Second PxTime::getElapsedSeconds() {
  Second now = getTimeSeconds(), diff = now - mLastTime;
  mLastTime = now;
  return diff;
}
PxTime::Second PxTime::peekElapsedSeconds() {
  return getTimeSeconds() - mLastTime;
}
PxTime::Second PxTime::getLastTime() const {
  return mLastTime;
}
PxCounterFrequencyToTensOfNanos PxTime::getCounterFrequency() {
  return PxCounterFrequencyToTensOfNanos(1, 10);
}
uint64_t PxTime::getCurrentCounterValue() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return uint64_t(t.tv_sec) * 1000000000ull + uint64_t(t.tv_nsec);
}

} // namespace physx
