#pragma once

#include <cstdint>
#include <Wire.h>
#include "os/os.hpp"
#include "shared.hpp"
#include "task.hpp"

constexpr uint32_t TASK_A_STACK_SIZE = 512;
constexpr uint32_t TASK_B_STACK_SIZE = 512;

// === STACK DEFINITIONS ===
alignas(8) static uint32_t taskAStack[TASK_A_STACK_SIZE / sizeof(uint32_t)];
alignas(8) static uint32_t taskBStack[TASK_B_STACK_SIZE / sizeof(uint32_t)];

// === TASK FUNCTIONS ===
void taskA() {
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

void taskB() {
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

// === TASK CONTROL BLOCKS ===
static TaskControlBlock taskATCB = {
    .name = "Task A",
    .entry = taskA,
    .stackBase = taskAStack,
    .stackSize = TASK_A_STACK_SIZE,
    .savedStackPointer = nullptr,
    .state = TaskState::Ready,
    .wakeTick = 0,
    .waitingOn = nullptr,
};

static TaskControlBlock taskBTCB = {
    .name = "Task B",
    .entry = taskB,
    .stackBase = taskBStack,
    .stackSize = TASK_B_STACK_SIZE,
    .savedStackPointer = nullptr,
    .state = TaskState::Ready,
    .wakeTick = 0,
    .waitingOn = nullptr,
};
