#include "tasks.hpp"
#include "os/os.hpp"
#include "task.hpp"
#include "tasks/tasks.hpp"

static Task<512> distanceTask{"distance", distance_task_entry};
static Task<512> pixelsTask{"pixels", pixels_task_entry};

// Registration order matters: os_start() runs the first registered task first, then
// scheduling is round-robin in this order. Bump MAX_TASKS (os/scheduler.hpp) when adding one.
void tasks_register() {
  os_create_task(distanceTask.tcb);
  os_create_task(pixelsTask.tcb);
}
