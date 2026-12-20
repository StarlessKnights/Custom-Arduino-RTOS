#pragma once

#include <cstdint>

enum class TaskState : uint8_t { Ready, Running, Blocked, Terminated };

struct Mutex;

// Smallest stack a task may have: the initial context frame (72 B) plus headroom.
constexpr uint32_t MIN_TASK_STACK_SIZE = 128;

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

// A statically allocated task: owns its stack and TCB, so the stack size is written once.
//   static Task<512> sensor{"sensor", sensorEntry};
template <uint32_t StackBytes>
struct Task {
  static_assert(StackBytes >= MIN_TASK_STACK_SIZE, "task stack too small");
  static_assert(StackBytes % 8 == 0, "task stack size must be a multiple of 8 bytes");

  alignas(8) uint32_t stack[StackBytes / sizeof(uint32_t)];
  TaskControlBlock tcb;

  constexpr Task(const char* name, void (*entry)())
      : stack{}, tcb{name, entry, stack, StackBytes, nullptr, TaskState::Ready, 0, nullptr} {}
};
