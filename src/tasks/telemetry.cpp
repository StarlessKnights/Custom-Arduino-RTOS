#include <cstdint>
#include <Arduino.h>
#include "os/os.hpp"
#include "shared.hpp"
#include "tasks/tasks.hpp"

struct LogSample {
  uint32_t tick;
  int distanceMm;
};

void telemetry_task_entry() {
  // 240 log samples each 8 bytes = 1920 bytes = 1.875 KiB
  volatile LogSample logBuffer[240];
  volatile uint32_t logIndex = 0;

  while (true) {
    uint32_t tick;
    int distanceMm;

    __disable_irq();

    tick = g_ticks;
    distanceMm = latestDistanceMm;

    __enable_irq();

    logBuffer[logIndex].tick = tick;
    logBuffer[logIndex].distanceMm = distanceMm;
    logIndex = (logIndex + 1) % (sizeof(logBuffer) / sizeof(logBuffer[0]));

    os_delay(100);
  }
}
