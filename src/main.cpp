#include <Arduino.h>
#include "task.hpp"
#include "os/os.hpp"

constexpr uint32_t TASK_A_STACK_SIZE = 256;

alignas(8) static uint32_t taskAStack[TASK_A_STACK_SIZE / sizeof(uint32_t)];

void taskA() {
  while (true) {
    __asm volatile("nop");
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

void setup() {
  os_init();

  os_create_task(taskATCB, taskADefinition);

  os_start();
}

void loop() {}