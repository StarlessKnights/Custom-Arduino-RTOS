#pragma once

#include <cstdint>
#include "os/timing.hpp"

enum class TaskState : uint8_t { Ready, Running, Blocked, Waiting, Terminated };

struct Mutex;

// initial ctx frame is 17 * 4 which is 68
constexpr uint32_t MIN_TASK_STACK_SIZE = 128;

struct TaskControlBlock {
  const char* name;
  void (*entry)();
  uint32_t* stackBase;
  uint32_t stackSize;  // bytes

  uint32_t* savedStackPointer;  // sp saved from task
  TaskState state;
  uint32_t wakeTick;
  Mutex* waitingOn;

  uint8_t priority;      // effective; higher runs first, raised by priority inheritance
  uint8_t basePriority;  // as given at construction

  volatile uint32_t lastError;  // 0 = none, set by the task itself

  TaskTiming timing;
};

struct Mutex {
  volatile bool locked;
  TaskControlBlock* owner;
};

template <uint32_t StackBytes>
struct Task {
  static_assert(StackBytes >= MIN_TASK_STACK_SIZE, "task stack too small");
  static_assert(StackBytes % 8 == 0, "task stack size must be a multiple of 8 bytes");

  alignas(8) uint32_t stack[StackBytes / sizeof(uint32_t)];
  TaskControlBlock tcb;

  constexpr Task(const char* name, void (*entry)(), uint8_t priority)
      : stack{}, tcb{name, entry, stack, StackBytes, nullptr, TaskState::Ready, 0, nullptr, priority, priority} {}
};
