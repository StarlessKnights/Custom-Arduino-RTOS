#pragma once

#include <cstdint>

enum class TaskState : uint8_t { Ready, Running, Blocked, Terminated };

struct TaskDefinition {
  const char* name;

  void (*entry)();

  uint32_t* stackBase;
  uint32_t stackSize;
};

struct TaskControlBlock {
  // sp saved from task
  uint32_t* savedStackPointer;
  const TaskDefinition* definition;
  TaskState state;
  uint32_t wakeTick;
};
