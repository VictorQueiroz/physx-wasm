#pragma once
// The host steps PhysX synchronously on its simulation thread (native tests and the single-threaded WASI
// reactor alike): every task runs to completion inside submitTask, so a simulate() has finished all of its
// work before it returns and fetchResults(true) never waits for another thread.
#include "task/PxCpuDispatcher.h"
#include "task/PxTask.h"

namespace port_physx {

class InlineDispatcher final : public physx::PxCpuDispatcher {
public:
  void submitTask(physx::PxBaseTask &task) override {
    task.run();
    task.release();
  }
  uint32_t getWorkerCount() const override { return 0; }
};

} // namespace port_physx
