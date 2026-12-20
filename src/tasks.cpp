#include "tasks.hpp"
#include "os/os.hpp"
#include "task_def.hpp"

// Registration order matters: os_start() runs the first registered task first, then
// scheduling is round-robin in this order. Bump MAX_TASKS (os/scheduler.hpp) when adding one.
void tasks_register() {
  os_create_task(taskA.tcb);
  os_create_task(taskB.tcb);
}
