#pragma once

#include "task.hpp"

constexpr uintptr_t SCB_CPACR_ADDR = 0xE000ED88;
constexpr uint32_t CPACR_FPU_MASK = (0xFUL << 20);  // bits 20-23 (CP10 and CP11)

inline volatile uint32_t g_ticks = 0;
static constexpr uint32_t SCB_ICSR = 0xE000ED04;
static constexpr uint32_t PENDSVSET_BIT = (1UL << 28);

inline void os_disable_fpu() {
  volatile uint32_t* cpacr = reinterpret_cast<volatile uint32_t*>(SCB_CPACR_ADDR);
  *cpacr &= ~CPACR_FPU_MASK;
  __asm volatile("dsb" ::: "memory");
  __asm volatile("isb" ::: "memory");
}

inline void os_enable_fpu() {
  volatile uint32_t* cpacr = reinterpret_cast<volatile uint32_t*>(SCB_CPACR_ADDR);
  *cpacr |= CPACR_FPU_MASK;

  __asm volatile("dsb");
  __asm volatile("isb");
}

void os_init();

void os_delay(uint32_t ms);

extern "C" uint32_t* os_switch_context(uint32_t* outgoing_sp);

// Registers a statically allocated task. Traps (os_fatal) on an invalid task or a full table.
// Registration order is run order for the first task: os_start() runs the first registered task.
void os_create_task(TaskControlBlock& tcb);
[[noreturn]] void os_fatal();
void os_start();

void os_mutex_init(Mutex* m);
void os_mutex_lock(Mutex* m);
void os_mutex_unlock(Mutex* m);

extern "C" void SysTick_Handler();
