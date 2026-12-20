#include "os/os.hpp"
#include <Arduino.h>
#include "os/scheduler.hpp"

constexpr uint32_t MIN_TASK_STACK_SIZE = 64;
constexpr uint32_t CONTEXT_WORDS = 18;
constexpr uint32_t EXC_RETURN_THREAD_PSP_BASIC = 0xFFFFFFFD;
constexpr uint32_t CONTEXT_BYTES = CONTEXT_WORDS * sizeof(uint32_t);

// kernel-owned idle task
constexpr uint32_t IDLE_STACK_BYTES = 128;
alignas(8) static uint32_t idleStack[IDLE_STACK_BYTES / sizeof(uint32_t)];
static TaskControlBlock idleTcb;

static void idle_entry() {
  while (true) {
    __asm volatile("wfi");
  }
}

[[noreturn]] void os_fatal() {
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
  // Layout (low -> high): r4-r11 [0..7], EXC_RETURN [8], r0-r3,r12 [9..13], LR [14], PC [15], xPSR [16], pad [17]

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

extern "C" uint32_t* os_switch_context(uint32_t* outgoing_sp) {
  scheduler.currentTask->savedStackPointer = outgoing_sp;

  if (scheduler.currentTask->state == TaskState::Running) {
    scheduler.currentTask->state = TaskState::Ready;
  }

  // The idle task is not in the table. If it was running, start the scan so
  // that the first candidate is taskTable[0].
  uint32_t currentIndex = scheduler.taskCount - 1;
  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    if (scheduler.taskTable[i] == scheduler.currentTask) {
      currentIndex = i;
      break;
    }
  }

  for (uint32_t offset = 1; offset <= scheduler.taskCount; offset++) {
    uint32_t nextIndex = (currentIndex + offset) % scheduler.taskCount;
    TaskControlBlock* candidate = scheduler.taskTable[nextIndex];

    if (candidate->state == TaskState::Ready) {
      scheduler.currentTask = candidate;
      scheduler.currentTask->state = TaskState::Running;

      return scheduler.currentTask->savedStackPointer;
    }
  }

  // nothing runnable: fall back to the idle task
  scheduler.currentTask = scheduler.idleTask;
  scheduler.currentTask->state = TaskState::Running;

  return scheduler.currentTask->savedStackPointer;
}

// Builds the initial context and resets runtime state. Traps on an invalid task.
static void prepare_task(TaskControlBlock& tcb) {
  if (tcb.entry == nullptr || tcb.stackBase == nullptr || tcb.stackSize < MIN_TASK_STACK_SIZE) {
    os_fatal();
  }

  uint32_t* initialSP = os_build_initial_stack(tcb);
  if (initialSP == nullptr) {
    os_fatal();
  }

  tcb.savedStackPointer = initialSP;
  tcb.state = TaskState::Ready;
  tcb.wakeTick = 0;
  tcb.waitingOn = nullptr;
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

  // set pendsv to lowest priority
  *(volatile uint32_t*)0xE000ED20 |= (0xFFUL << 16);

  // configure systick for 1ms ticks
  static constexpr uint32_t SYST_CSR = 0xE000E010;
  static constexpr uint32_t SYST_RVR = 0xE000E014;
  static constexpr uint32_t SYST_CVR = 0xE000E018;

  *(volatile uint32_t*)SYST_RVR = F_CPU / 1000 - 1;  // reload value (1 ms)
  *(volatile uint32_t*)SYST_CVR = 0;          // clear current value
  *(volatile uint32_t*)SYST_CSR = 0x07;

  TaskControlBlock* first = scheduler.taskTable[0];
  first->state = TaskState::Running;
  scheduler.currentTask = first;
  scheduler.running = true;

  // skip reserved portion of stack
  uint32_t* topOfStack = first->savedStackPointer + CONTEXT_WORDS;

  start_first_task(topOfStack, first->entry, task_exit_trampoline);
}

extern "C" void SysTick_Handler() {
  g_ticks++;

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
      __enable_irq();
      return;
    }

    scheduler.currentTask->waitingOn = m;
    scheduler.currentTask->state = TaskState::Blocked;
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

  bool wokeSomeone = false;
  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    TaskControlBlock* t = scheduler.taskTable[i];
    if (t->state == TaskState::Blocked && t->waitingOn == m) {
      t->waitingOn = nullptr;
      t->state = TaskState::Ready;
      wokeSomeone = true;

      break;  // Wake one waiter at a time
    }
  }

  __enable_irq();

  if (wokeSomeone) {
    *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
    __asm volatile("dsb");
    __asm volatile("isb");
  }
}
