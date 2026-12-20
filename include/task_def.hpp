#pragma once

#include <cstdint>
#include <Wire.h>
#include "os/os.hpp"
#include "shared.hpp"
#include "task.hpp"

constexpr uint32_t TASK_IDLE_STACK_SIZE = 128;
constexpr uint32_t TASK_A_STACK_SIZE = 512;
constexpr uint32_t TASK_B_STACK_SIZE = 512;

// === STACK DEFINITIONS ===
alignas(8) static uint32_t idleTaskStack[TASK_IDLE_STACK_SIZE / sizeof(uint32_t)];
alignas(8) static uint32_t taskAStack[TASK_A_STACK_SIZE / sizeof(uint32_t)];
alignas(8) static uint32_t taskBStack[TASK_B_STACK_SIZE / sizeof(uint32_t)];

// === TASK FUNCTIONS ===
void taskIdle() {
  while (true) {
    __asm volatile("wfi");
  }
}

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

// === TASK DEFINITIONS ===
static const TaskDefinition taskIdleDefinition = {
    .name = "Idle Task",
    .entry = taskIdle,
    .stackBase = idleTaskStack,
    .stackSize = TASK_IDLE_STACK_SIZE,
};

static const TaskDefinition taskADefinition = {
    .name = "Task A",
    .entry = taskA,
    .stackBase = taskAStack,
    .stackSize = TASK_A_STACK_SIZE,
};

static const TaskDefinition taskBDefinition = {
    .name = "Task B",
    .entry = taskB,
    .stackBase = taskBStack,
    .stackSize = TASK_B_STACK_SIZE,
};

// === TASK CONTROL BLOCKS ===
static TaskControlBlock taskIdleTCB = {
    .savedStackPointer = nullptr,
    .definition = &taskIdleDefinition,
    .state = TaskState::Ready,
    .wakeTick = 0,
    .waitingOn = nullptr,
};

static TaskControlBlock taskATCB = {
    .savedStackPointer = nullptr,
    .definition = &taskADefinition,
    .state = TaskState::Ready,
    .wakeTick = 0,
    .waitingOn = nullptr,
};

static TaskControlBlock taskBTCB = {
    .savedStackPointer = nullptr,
    .definition = &taskBDefinition,
    .state = TaskState::Ready,
    .wakeTick = 0,
    .waitingOn = nullptr,
};
