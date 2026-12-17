#include "os/os.hpp"
#include "os/scheduler.hpp"

void os_init() {
  scheduler.currentTask = nullptr;
  scheduler.taskCount = 0;
  scheduler.running = false;

  for (uint32_t i = 0; i < MAX_TASKS; i++) {
    scheduler.taskTable[i] = nullptr;
  }
}