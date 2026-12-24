#pragma once

#include <cstdint>

struct TaskControlBlock;

// all times are in CPU cycles
struct TimingStat {
  uint32_t lastCycles;
  uint32_t minCycles;
  uint32_t maxCycles;
  uint32_t count;
  uint64_t sumCycles;
};

struct TaskTiming {
  uint64_t cpuCycles;  // all CPU time used, inside cycles or not

  TimingStat execution;  // CPU time between begin and end
  TimingStat response;   // elapsed time between begin and end
  TimingStat period;     // start to start of completed cycles

  // the open cycle
  uint64_t startCycles;
  uint64_t startCpuCycles;
  bool open;

  // the last completed cycle
  uint64_t previousStartCycles;
  bool hasPrevious;
};

// set from GDB to clear every task's stats at the next tick
inline volatile bool g_timingResetRequested = false;
inline volatile uint32_t g_timingCyclesPerUs = 0;  // for GDB

void os_cycle_begin();
void os_cycle_end();

// kernel hooks
void os_timing_start();
void os_timing_switch_out(TaskControlBlock& outgoing);
void os_timing_tick();
