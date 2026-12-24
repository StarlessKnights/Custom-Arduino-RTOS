#include "os/timing.hpp"
#include <Arduino.h>
#include "os/os.hpp"
#include "os/scheduler.hpp"

static constexpr uint32_t SYST_CVR_ADDR = 0xE000E018;
static constexpr uint32_t PENDSTSET_BIT = (1UL << 26);
static constexpr uint32_t CYCLES_PER_TICK = F_CPU / 1000;

// when the running task was last charged from
static uint64_t chargedUpTo = 0;

// cycles since os_start. call with interrupts disabled.
static uint64_t now_cycles() {
  volatile uint32_t* cvr = reinterpret_cast<volatile uint32_t*>(SYST_CVR_ADDR);
  volatile uint32_t* icsr = reinterpret_cast<volatile uint32_t*>(SCB_ICSR);

  uint32_t ticks = g_ticks;
  uint32_t value = *cvr;

  // the counter wrapped but SysTick_Handler hasn't counted it yet
  if (*icsr & PENDSTSET_BIT) {
    ticks++;
    value = *cvr;
  }

  // SysTick counts down and ticks on reaching 0
  const uint32_t intoTick = value == 0 ? 0 : CYCLES_PER_TICK - value;

  return static_cast<uint64_t>(ticks) * CYCLES_PER_TICK + intoTick;
}

static void record(TimingStat& stat, uint64_t cycles) {
  const uint32_t value = static_cast<uint32_t>(cycles);

  if (stat.count == 0 || value < stat.minCycles) {
    stat.minCycles = value;
  }

  if (value > stat.maxCycles) {
    stat.maxCycles = value;
  }

  stat.lastCycles = value;
  stat.sumCycles += value;
  stat.count++;
}

void os_cycle_begin() {
  __disable_irq();

  TaskTiming& timing = scheduler.currentTask->timing;
  const uint64_t now = now_cycles();

  timing.startCycles = now;
  timing.startCpuCycles = timing.cpuCycles + (now - chargedUpTo);
  timing.open = true;

  __enable_irq();
}

void os_cycle_end() {
  __disable_irq();

  TaskTiming& timing = scheduler.currentTask->timing;

  if (timing.open) {
    const uint64_t now = now_cycles();

    record(timing.execution, timing.cpuCycles + (now - chargedUpTo) - timing.startCpuCycles);
    record(timing.response, now - timing.startCycles);

    if (timing.hasPrevious) {
      record(timing.period, timing.startCycles - timing.previousStartCycles);
    }

    timing.previousStartCycles = timing.startCycles;
    timing.hasPrevious = true;
    timing.open = false;
  }

  __enable_irq();
}

void os_timing_start() {
  g_timingCyclesPerUs = F_CPU / 1000000;
  chargedUpTo = 0;
}

void os_timing_switch_out(TaskControlBlock& outgoing) {
  __disable_irq();

  const uint64_t now = now_cycles();
  outgoing.timing.cpuCycles += now - chargedUpTo;
  chargedUpTo = now;

  __enable_irq();
}

void os_timing_tick() {
  if (!g_timingResetRequested) {
    return;
  }

  __disable_irq();

  for (uint32_t i = 0; i < scheduler.taskCount; i++) {
    scheduler.taskTable[i]->timing = {};
  }

  scheduler.idleTask->timing = {};
  chargedUpTo = now_cycles();
  g_timingResetRequested = false;

  __enable_irq();
}
