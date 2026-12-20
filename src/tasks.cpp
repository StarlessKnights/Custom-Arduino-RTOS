#include "tasks.hpp"
#include "os/os.hpp"
#include "task.hpp"
#include "tasks/tasks.hpp"

static Task<512> distanceTask{"distance", distance_task_entry};
static Task<512> pixelsTask{"pixels", pixels_task_entry};
static Task<512> buzzerTask{"buzzer", buzzer_task_entry};
static Task<4096> telemetryTask{"telemetry", telemetry_task_entry};

void tasks_register() {
  os_create_task(distanceTask.tcb);
  os_create_task(pixelsTask.tcb);
  os_create_task(buzzerTask.tcb);
  os_create_task(telemetryTask.tcb);
}
