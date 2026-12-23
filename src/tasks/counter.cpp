#include <Arduino.h>
#include "os/os.hpp"
#include "tasks/tasks.hpp"

void counter_task_entry() {
  uint32_t count = 0;

  while (true) {
    Serial.println(count++);
    os_delay(1000);
  }
}
