#include "tasks.hpp"
#include "os/os.hpp"
#include "task.hpp"
#include "tasks/tasks.hpp"

static Task<1024> movementTask{"movement", movement_task_entry, 1};
static Task<1024> servoTask{"servo", servo_task_entry, 1};
static Task<1024> telemetryTask{"telemetry", telemetry_task_entry, 0};
static Task<2048> i2cBridgeTask{"i2cbridge", i2cbridge_task_entry, 2};

const TaskControlBlock& movement_tcb() {
  return movementTask.tcb;
}

void tasks_register() {
  os_create_task(movementTask.tcb);
  os_create_task(servoTask.tcb);
  os_create_task(i2cBridgeTask.tcb);
  os_create_task(telemetryTask.tcb);
}
