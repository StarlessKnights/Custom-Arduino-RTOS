#include "os/os.hpp"
#include "os/scheduler.hpp"

constexpr uint32_t MIN_TASK_STACK_SIZE = 128;
constexpr uint32_t CONTEXT_WORDS = 16;
constexpr uint32_t CONTEXT_BYTES = CONTEXT_WORDS * sizeof(uint32_t);

extern "C" [[noreturn]]
void start_first_task(uint32_t* psp, void (*entry)(), void (*task_exit)());

void os_init() {
  os_disable_fpu();

  scheduler.currentTask = nullptr;
  scheduler.taskCount = 0;
  scheduler.running = false;

  for (uint32_t i = 0; i < MAX_TASKS; i++) {
    scheduler.taskTable[i] = nullptr;
  }
}

[[noreturn]]
void task_exit_trampoline() {
  scheduler.currentTask->state = TaskState::Terminated;

  while (true) {
    __asm volatile("svc #0");
  }
}

uint32_t* os_build_initial_stack(const TaskDefinition& definition) {
  if (definition.stackBase == nullptr || definition.entry == nullptr || definition.stackSize < CONTEXT_BYTES) {
    return nullptr;
  }

  uintptr_t stackEnd = reinterpret_cast<uintptr_t>(definition.stackBase) + definition.stackSize;

  // byte align the stack pointer to 8 bytes.
  stackEnd &= ~static_cast<uintptr_t>(0x7);

  auto* sp = reinterpret_cast<uint32_t*>(stackEnd);

  // reserve 16 words inside the existing stack for the initial context (registers)
  sp -= CONTEXT_WORDS;

  // in the case that alignment somehow pushes the ptr below the stack base
  if (sp < definition.stackBase) {
    return nullptr;
  }

  // Initialize register context at 0
  for (uint32_t i = 0; i < CONTEXT_WORDS; i++) {
    sp[i] = 0;
  }

  // LR register
  sp[13] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task_exit_trampoline));

  // PC register
  sp[14] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(definition.entry));

  // xPSR register with thumb bit set
  sp[15] = 0x01000000;

  return sp;
}

extern "C" uint32_t* os_switch_context(uint32_t* outgoing_sp) {
  scheduler.currentTask->savedStackPointer = outgoing_sp;

  if (scheduler.currentTask->state == TaskState::Running) {
    scheduler.currentTask->state = TaskState::Ready;
  }

  uint32_t currentIndex = 0;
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

  while (true) {
    __asm volatile("wfi");
  }
}

bool os_create_task(TaskControlBlock& tcb, const TaskDefinition& definition) {
  // validation
  if (definition.entry == nullptr || definition.stackBase == nullptr || definition.stackSize < MIN_TASK_STACK_SIZE ||
      scheduler.taskCount >= MAX_TASKS) {
    return false;
  }

  uint32_t* initialSP = os_build_initial_stack(definition);
  if (initialSP == nullptr) {
    return false;
  }

  tcb.savedStackPointer = initialSP;
  tcb.definition = &definition;
  tcb.state = TaskState::Ready;

  scheduler.taskTable[scheduler.taskCount] = &tcb;
  scheduler.taskCount++;

  return true;
}

void os_start() {
  if (scheduler.taskCount == 0) {
    return;
  }

  // set pendsv to lowest priority
  *(volatile uint32_t*)0xE000ED20 |= (0xFFUL << 16);

  // configure systick for 1ms ticks
  static constexpr uint32_t SYST_CSR = 0xE000E010;
  static constexpr uint32_t SYST_RVR = 0xE000E014;
  static constexpr uint32_t SYST_CVR = 0xE000E018;

  *(volatile uint32_t*)SYST_RVR = 48000 - 1;  // reload value (1 ms)
  *(volatile uint32_t*)SYST_CVR = 0;          // clear current value
  *(volatile uint32_t*)SYST_CSR = 0x07;

  TaskControlBlock* first = scheduler.taskTable[0];
  first->state = TaskState::Running;
  scheduler.currentTask = first;
  scheduler.running = true;

  // skip reserved portion of stack
  uint32_t* topOfStack = first->savedStackPointer + CONTEXT_WORDS;

  start_first_task(topOfStack, first->definition->entry, task_exit_trampoline);
}

extern "C" void SysTick_Handler() {
  g_ticks++;
  *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
}