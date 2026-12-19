#pragma once

#include <cstdint>
#include "os/os.hpp"
#include "task.hpp"
#include "shared.hpp"

constexpr uint32_t TASK_IDLE_STACK_SIZE = 128;
constexpr uint32_t TASK_A_STACK_SIZE = 256;
constexpr uint32_t TASK_B_STACK_SIZE = 256;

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
    os_mutex_lock(&sharedMutex);

    shared.a++;

    for (volatile int i = 0; i < 500; i++) {
    }

    shared.b++;

    os_mutex_unlock(&sharedMutex);
  }
}

void taskB() {
  while (true) {
    os_mutex_lock(&sharedMutex);

    if (shared.a != shared.b) {
      shared.mismatches++;
    }

    os_mutex_unlock(&sharedMutex);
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
