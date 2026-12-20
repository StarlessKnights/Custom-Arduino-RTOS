#include <Arduino.h>
#include "os/os.hpp"
#include "tasks/tasks.hpp"
#include "shared.hpp"

void buzzer_task_entry() {
  while (true) {
    int d = latestDistanceMm;

    if (d <= 0 || d > 400) {
      os_mutex_lock(&i2cMutex);

      buzzer.noTone();

      os_mutex_unlock(&i2cMutex);

      os_delay(100);
      continue;
    }

    int clamped = constrain(d, 50, 400);
    uint32_t pauseMs = map(clamped, 50, 400, 40, 500);

    int freqHz = map(clamped, 50, 400, 1200, 500);

    os_mutex_lock(&i2cMutex);
    buzzer.tone(freqHz, 40);
    os_mutex_unlock(&i2cMutex);

    os_delay(40);
    os_delay(pauseMs);
  }
}
