#include "os/os.hpp"
#include "tasks/tasks.hpp"

void counter_task_entry() {
  volatile uint32_t count = 0;

  while (true) {
    count++;
    os_delay(1000);
  }
}
