#pragma once

#include "task.hpp"

constexpr uint8_t MAX_TASKS = 3;

struct Scheduler {
  TaskControlBlock* currentTask;
  TaskControlBlock* idleTask;
  TaskControlBlock* taskTable[MAX_TASKS];
  uint32_t taskCount;
  bool running;
};

inline static Scheduler scheduler;
