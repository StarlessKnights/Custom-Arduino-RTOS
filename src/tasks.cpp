#include "tasks.hpp"
#include "os/os.hpp"
#include "task.hpp"
#include "tasks/tasks.hpp"

static Task<1024> counterTask{"counter", counter_task_entry, 1};
static Task<1024> i2cBridgeTask{"i2cbridge", i2cbridge_task_entry, 255};

void tasks_register() {
  os_create_task(counterTask.tcb);
  os_create_task(i2cBridgeTask.tcb);
}
