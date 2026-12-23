#include "tasks.hpp"
#include "os/os.hpp"
#include "task.hpp"
#include "tasks/tasks.hpp"

static Task<1024> counterTask{"counter", counter_task_entry, 1};

void tasks_register() {
  os_create_task(counterTask.tcb);
}
