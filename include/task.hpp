#pragma once

#include <cstdint>

enum class TaskState : uint8_t { Ready, Running, Blocked, Terminated };

struct Mutex;

struct TaskControlBlock {
  // static description (set once at declaration)
  const char* name;
  void (*entry)();
  uint32_t* stackBase;
  uint32_t stackSize;  // bytes

  // runtime state
  uint32_t* savedStackPointer;  // sp saved from task
  TaskState state;
  uint32_t wakeTick;
  Mutex* waitingOn;
};

struct Mutex {
  volatile bool locked;
  TaskControlBlock* owner;
};
