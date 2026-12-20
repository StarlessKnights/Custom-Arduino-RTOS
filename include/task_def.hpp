#pragma once

#include <cstdint>
#include <Wire.h>
#include "os/os.hpp"
#include "shared.hpp"
#include "task.hpp"

// === TASK FUNCTIONS ===
void taskAEntry() {
  while (true) {
    os_mutex_lock(&i2cMutex);

    if (distance.available()) {
      latestDistanceMm = distance.get();
    } else {
      latestDistanceMm = -1;
    }

    os_mutex_unlock(&i2cMutex);

    os_delay(50);
  }
}

void taskBEntry() {
  while (true) {
    int d = latestDistanceMm;

    int litCount = 0;
    if (d > 0) {
      int clamped = constrain(d, 50, 400);
      litCount = map(clamped, 400, 50, 0, 8);
    }

    ModulinoColor color = GREEN;
    if (litCount >= 6) {
      color = RED;
    } else if (litCount >= 3) {
      color = YELLOW;
    }

    os_mutex_lock(&i2cMutex);

    pixels.clear();
    for (int i = 0; i < litCount; i++) {
      pixels.set(i, color, 20);  // brightness 0-100
    }
    pixels.show();

    os_mutex_unlock(&i2cMutex);

    os_delay(50);
  }
}

// === TASKS ===
static Task<512> taskA{"Task A", taskAEntry};
static Task<512> taskB{"Task B", taskBEntry};
