#include <Arduino.h>
#include "task.hpp"
#include "os/os.hpp"

constexpr uint32_t TASK_A_STACK_SIZE = 256;
constexpr uint32_t TASK_B_STACK_SIZE = 256;

alignas(8) static uint32_t taskAStack[TASK_A_STACK_SIZE / sizeof(uint32_t)];
alignas(8) static uint32_t taskBStack[TASK_B_STACK_SIZE / sizeof(uint32_t)];

void taskA() {
  volatile uint32_t taskACounter = 0;

  while (true) {
    taskACounter++;

    if (taskACounter % 2'000'000 == 0) {
      __asm volatile("nop");
      return;
    }

    __asm volatile("svc #0");
  }
}

void taskB() {
  volatile uint32_t taskBCounter = 0;

  while (true) {
    taskBCounter++;

    if (taskBCounter % 3'000'000 == 0) {
      __asm volatile("nop");
      return;
    }

    __asm volatile("svc #0");
  }
}

static const TaskDefinition taskADefinition = {
    .name = "Task A",
    .entry = taskA,
    .stackBase = taskAStack,
    .stackSize = TASK_A_STACK_SIZE,
};

static TaskControlBlock taskATCB = {
    .savedStackPointer = nullptr,
    .definition = &taskADefinition,
    .state = TaskState::Ready,
};

static const TaskDefinition taskBDefinition = {
    .name = "Task B",
    .entry = taskB,
    .stackBase = taskBStack,
    .stackSize = TASK_B_STACK_SIZE,
};

static TaskControlBlock taskBTCB = {
    .savedStackPointer = nullptr,
    .definition = &taskBDefinition,
    .state = TaskState::Ready,
};

void setup() {
  os_init();

  os_create_task(taskATCB, taskADefinition);
  os_create_task(taskBTCB, taskBDefinition);

  os_start();
}

void loop() {}