#include "os/os.hpp"
#include <Arduino.h>
#include "os/scheduler.hpp"

constexpr uint32_t CONTEXT_WORDS = 17;
constexpr uint32_t EXC_RETURN_THREAD_PSP_BASIC = 0xFFFFFFFD;
constexpr uint32_t CONTEXT_BYTES = CONTEXT_WORDS * sizeof(uint32_t);
constexpr uint32_t STACK_FILL_PATTERN = 0xDEADBEEF;

// kernel-owned idle task
constexpr uint32_t IDLE_STACK_BYTES = 128;
alignas(8) static uint32_t idleStack[IDLE_STACK_BYTES / sizeof(uint32_t)];
static TaskControlBlock idleTcb;

static void idle_entry() {
  while (true) {
    __asm volatile("wfi");
  }
}

[[noreturn]]
void os_fatal() {
  __disable_irq();

  while (true) {
    __asm volatile("bkpt #0");
  }
}

extern "C" [[noreturn]]
void start_first_task(uint32_t* psp, void (*entry)(), void (*task_exit)());

static void prepare_task(TaskControlBlock& tcb);

void os_init() {
  os_enable_fpu();

  scheduler.currentTask = nullptr;
  scheduler.idleTask = nullptr;
  scheduler.taskCount = 0;
  scheduler.running = false;

  for (uint32_t i = 0; i < MAX_TASKS; i++) {
    scheduler.taskTable[i] = nullptr;
  }

  idleTcb = {};
  idleTcb.name = "Idle";
  idleTcb.entry = idle_entry;
  idleTcb.stackBase = idleStack;
  idleTcb.stackSize = IDLE_STACK_BYTES;
  prepare_task(idleTcb);
  scheduler.idleTask = &idleTcb;
}

[[noreturn]]
void task_exit_trampoline() {
  scheduler.currentTask->state = TaskState::Terminated;

  while (true) {
    __asm volatile("svc #0");
  }
}

static uint32_t* os_build_initial_stack(const TaskControlBlock& definition) {
  // Layout (low -> high): r4-r11 [0..7], EXC_RETURN [8], r0-r3,r12 [9..13], LR [14], PC [15], xPSR [16]

  if (definition.stackBase == nullptr || definition.entry == nullptr || definition.stackSize < CONTEXT_BYTES) {
    return nullptr;
  }

  uintptr_t stackEnd = reinterpret_cast<uintptr_t>(definition.stackBase) + definition.stackSize;

  // byte align the stack pointer to 8 bytes.
  stackEnd &= ~static_cast<uintptr_t>(0x7);

  auto* sp = reinterpret_cast<uint32_t*>(stackEnd);

  // reserve words inside the existing stack for the initial context (registers)
  sp -= CONTEXT_WORDS;

  // in the case that alignment somehow pushes the ptr below the stack base
  if (sp < definition.stackBase) {
    return nullptr;
  }

  // Initialize register context at 0
  for (uint32_t i = 0; i < CONTEXT_WORDS; i++) {
    sp[i] = 0;
  }

  // Fresh tasks haven't touched the FPU, so they use the standard frame
  sp[8] = EXC_RETURN_THREAD_PSP_BASIC;

  // LR register
  sp[14] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task_exit_trampoline));

  // PC register
  sp[15] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(definition.entry));

  // xPSR register with thumb bit set
  sp[16] = 0x01000000;

  return sp;
}

void os_delay(uint32_t ms) {
  if (ms == 0) {
    // if no delay, immediately trigger PendSV
    *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
    return;
  }

  __disable_irq();
  scheduler.currentTask->wakeTick = g_ticks + ms;
  scheduler.currentTask->state = TaskState::Blocked;
  __enable_irq();

  *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
  __asm volatile("dsb");
  __asm volatile("isb");
}

void os_set_error(uint32_t code) {
  scheduler.currentTask->lastError = code;
}

// picks the highest-priority ready task, or the idle task if none is ready.
// taskTable is also the round-robin queue: the chosen task moves to the back,
// so equal priorities take turns even when higher ones run in between.
static TaskControlBlock* take_next_task() {
  uint32_t best = scheduler.taskCount;

  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    TaskControlBlock* candidate = scheduler.taskTable[i];

    if (candidate->state != TaskState::Ready) {
      continue;
    }

    if (best == scheduler.taskCount || candidate->priority > scheduler.taskTable[best]->priority) {
      best = i;
    }
  }

  if (best == scheduler.taskCount) {
    return scheduler.idleTask;
  }

  TaskControlBlock* next = scheduler.taskTable[best];

  for (uint32_t i = best + 1; i < scheduler.taskCount; i++) {
    scheduler.taskTable[i - 1] = scheduler.taskTable[i];
  }

  scheduler.taskTable[scheduler.taskCount - 1] = next;

  return next;
}

// true if the saved SP leaves room for a full context frame inside the task's stack
static bool stack_pointer_valid(const TaskControlBlock& tcb) {
  const uint32_t* sp = tcb.savedStackPointer;
  const uint32_t* end = tcb.stackBase + tcb.stackSize / sizeof(uint32_t);

  return sp >= tcb.stackBase && sp <= end - CONTEXT_WORDS;
}

extern "C" uint32_t* os_switch_context(uint32_t* outgoing_sp) {
  scheduler.currentTask->savedStackPointer = outgoing_sp;
  os_timing_switch_out(*scheduler.currentTask);

  if (scheduler.currentTask->state == TaskState::Running) {
    scheduler.currentTask->state = TaskState::Ready;
  }

  scheduler.currentTask = take_next_task();

  if (!stack_pointer_valid(*scheduler.currentTask)) {
    os_fatal();
  }

  scheduler.currentTask->state = TaskState::Running;

  return scheduler.currentTask->savedStackPointer;
}

// the owner of a mutux must have the same priority as the highest-priority task that is currently
// waiting on it. Call with interrupts disabled.
static void update_priorities() {
  // reset effective priorities to base priorities
  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    scheduler.taskTable[i]->priority = scheduler.taskTable[i]->basePriority;
  }

  // end loop when no more changes have been made
  bool changed = true;
  while (changed) {
    changed = false;

    for (uint32_t i = 0; i < scheduler.taskCount; i++) {
      TaskControlBlock* waiter = scheduler.taskTable[i];

      // only consider tasks that are blocked on a mutex
      if (waiter->state != TaskState::Blocked || waiter->waitingOn == nullptr) {
        continue;
      }

      // update owner's priority if it is lower than the waiter's priority
      TaskControlBlock* owner = waiter->waitingOn->owner;
      if (owner != nullptr && owner->priority < waiter->priority) {
        owner->priority = waiter->priority;
        changed = true;
      }
    }
  }
}

// Builds the initial context and resets runtime state. Traps on an invalid task.
static void prepare_task(TaskControlBlock& tcb) {
  if (tcb.entry == nullptr || tcb.stackBase == nullptr || tcb.stackSize < MIN_TASK_STACK_SIZE) {
    os_fatal();
  }

  for (uint32_t i = 0; i < tcb.stackSize / sizeof(uint32_t); i++) {
    tcb.stackBase[i] = STACK_FILL_PATTERN;
  }

  uint32_t* initialSP = os_build_initial_stack(tcb);
  if (initialSP == nullptr) {
    os_fatal();
  }

  tcb.savedStackPointer = initialSP;
  tcb.state = TaskState::Ready;
  tcb.wakeTick = 0;
  tcb.waitingOn = nullptr;
  tcb.lastError = 0;
  tcb.timing = {};
  tcb.priority = tcb.basePriority;
}

void os_create_task(TaskControlBlock& tcb) {
  if (scheduler.taskCount >= MAX_TASKS) {
    os_fatal();
  }

  prepare_task(tcb);

  scheduler.taskTable[scheduler.taskCount] = &tcb;
  scheduler.taskCount++;
}

void os_start() {
  if (scheduler.taskCount == 0) {
    os_fatal();
  }

  // no tick or context switch until start_first_task is running on PSP
  __disable_irq();

  // set pendsv to lowest priority
  *(volatile uint32_t*)0xE000ED20 |= (0xFFUL << 16);

  // configure systick for 1ms ticks
  static constexpr uint32_t SYST_CSR = 0xE000E010;
  static constexpr uint32_t SYST_RVR = 0xE000E014;
  static constexpr uint32_t SYST_CVR = 0xE000E018;

  *(volatile uint32_t*)SYST_RVR = F_CPU / 1000 - 1;  // reload value (1 ms)
  *(volatile uint32_t*)SYST_CVR = 0;                 // clear current value
  *(volatile uint32_t*)SYST_CSR = 0x07;

  os_timing_start();

  TaskControlBlock* first = take_next_task();
  first->state = TaskState::Running;
  scheduler.currentTask = first;
  scheduler.running = true;

  // skip reserved portion of stack
  uint32_t* topOfStack = first->savedStackPointer + CONTEXT_WORDS;

  start_first_task(topOfStack, first->entry, task_exit_trampoline);
}

extern "C" void SysTick_Handler() {
  g_ticks++;
  os_timing_tick();

  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    TaskControlBlock* t = scheduler.taskTable[i];

    if (t->state == TaskState::Blocked && t->waitingOn == nullptr) {
      if ((int32_t)(g_ticks - t->wakeTick) >= 0) {
        t->state = TaskState::Ready;
      }
    }
  }

  *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
}

void os_mutex_init(Mutex* m) {
  m->locked = false;
  m->owner = nullptr;
}

void os_mutex_lock(Mutex* m) {
  while (true) {
    __disable_irq();

    if (!m->locked) {
      m->locked = true;
      m->owner = scheduler.currentTask;
      update_priorities();
      __enable_irq();
      return;
    }

    scheduler.currentTask->waitingOn = m;
    scheduler.currentTask->state = TaskState::Blocked;
    update_priorities();
    __enable_irq();

    *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
    __asm volatile("dsb");
    __asm volatile("isb");
  }
}

void os_mutex_unlock(Mutex* m) {
  __disable_irq();

  if (m->owner != scheduler.currentTask) {
    __enable_irq();
    return;
  }

  m->locked = false;
  m->owner = nullptr;

  // wake the highest-priority waiter
  TaskControlBlock* waiter = nullptr;
  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    TaskControlBlock* t = scheduler.taskTable[i];
    if (t->state == TaskState::Blocked && t->waitingOn == m && (waiter == nullptr || t->priority > waiter->priority)) {
      waiter = t;
    }
  }

  if (waiter != nullptr) {
    waiter->waitingOn = nullptr;
    waiter->state = TaskState::Ready;
  }

  // drop any priority inherited through this mutex
  update_priorities();

  __enable_irq();

  if (waiter != nullptr) {
    *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
    __asm volatile("dsb");
    __asm volatile("isb");
  }
}
