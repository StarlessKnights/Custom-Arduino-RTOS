#include "os/os.hpp"
#include "tasks/shared.hpp"
#include "tasks/tasks.hpp"
#include <Arduino.h>

static constexpr uint32_t REPORT_PERIOD_MS = 500;

void telemetry_task_entry() {
  uint32_t lastTick = g_ticks;
  uint32_t lastUpdates = g_tiltUpdates;

  while (true) {
    os_delay(REPORT_PERIOD_MS);
    os_cycle_begin();

    const uint32_t now = g_ticks;
    const uint32_t updates = g_tiltUpdates;
    const float rateHz = (updates - lastUpdates) * 1000.0f / (now - lastTick);
    lastTick = now;
    lastUpdates = updates;

    Serial.print("tilt_deg=");
    Serial.print(g_tiltDegrees, 1);
    Serial.print(" filter_hz=");
    Serial.print(rateHz, 1);
    Serial.print(" movement_err=");
    Serial.println(movement_tcb().lastError);

    os_cycle_end();
  }
}
