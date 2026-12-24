define watermark
  set $i = 0
  set $n = $arg0.stackSize / 4
  while $i < $n && $arg0.stackBase[$i] == 0xdeadbeef
    set $i = $i + 1
  end
  printf "%s: %u of %u bytes used, %u free\n", $arg0.name, ($n - $i) * 4, $arg0.stackSize, $i * 4
end

define timing_stat
  if $arg0.count > 0
    printf "last %8u  min %8u  ", $arg0.lastCycles / $mhz, $arg0.minCycles / $mhz
    printf "avg %8u  max %8u  ", (unsigned)($arg0.sumCycles / $arg0.count / $mhz), $arg0.maxCycles / $mhz
    printf "(n=%u)\n", $arg0.count
  else
    printf "-\n"
  end
end

define timing_task
  set $load = (unsigned)($arg0->timing.cpuCycles * 1000 / $total)
  printf "%s: cpu %u.%u%%\n", $arg0->name, $load / 10, $load % 10
  printf "  exec    "
  timing_stat $arg0->timing.execution
  printf "  resp    "
  timing_stat $arg0->timing.response
  printf "  period  "
  timing_stat $arg0->timing.period
end

define timing
  set $mhz = g_timingCyclesPerUs
  set $total = scheduler.idleTask->timing.cpuCycles
  set $i = 0
  while $i < scheduler.taskCount
    set $total = $total + scheduler.taskTable[$i]->timing.cpuCycles
    set $i = $i + 1
  end
  if $total == 0
    printf "no timing data yet\n"
  else
    printf "over %u ms, times in us\n", (unsigned)($total / $mhz / 1000)
    set $i = 0
    while $i < scheduler.taskCount
      set $t = scheduler.taskTable[$i]
      timing_task $t
      set $i = $i + 1
    end
    set $t = scheduler.idleTask
    timing_task $t
  end
end

define timing_reset
  set var g_timingResetRequested = 1
  printf "stats will clear at the next tick after you continue\n"
end
