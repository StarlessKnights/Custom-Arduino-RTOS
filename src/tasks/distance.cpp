#include "tasks/tasks.hpp"
#include "os/os.hpp"
#include "shared.hpp"

void distance_task_entry() {
  while (true) {
    os_mutex_lock(&i2cMutex);

    if (distance.available()) {
      latestDistanceMm = distance.get();
    } else {
      latestDistanceMm = -1;
    }

    os_mutex_unlock(&i2cMutex);

    os_delay(50);
  }
}
