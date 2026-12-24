#include "os/os.hpp"
#include "tasks/shared.hpp"
#include "tasks/tasks.hpp"
#include <Arduino.h>

static constexpr uint32_t REPORT_PERIOD_MS = 500;

void telemetry_task_entry() {
  const volatile uint32_t& completedPeriods = movement_tcb().timing.period.count;

  uint32_t lastTick = g_ticks;
  uint32_t lastCount = completedPeriods;

  while (true) {
    os_delay(REPORT_PERIOD_MS);
    os_cycle_begin();

    const uint32_t now = g_ticks;
    const uint32_t count = completedPeriods;
    const uint32_t periods = count >= lastCount ? count - lastCount : count;
    const float rateHz = periods * 1000.0f / (now - lastTick);
    lastTick = now;
    lastCount = count;

    Serial.print("tilt_deg=");
    Serial.print(g_tiltDegrees, 1);
    Serial.print(" filter_hz=");
    Serial.print(rateHz, 1);
    Serial.print(" movement_err=");
    Serial.println(movement_tcb().lastError);

    os_cycle_end();
  }
}
