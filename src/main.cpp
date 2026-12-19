#include <Arduino.h>
#include "task_def.hpp"
#include "os/os.hpp"

void setup() {
  os_init();

  os_mutex_init(&sharedMutex);

  os_set_idle_task(taskIdleTCB, taskIdleDefinition);
  os_create_task(taskATCB, taskADefinition);
  os_create_task(taskBTCB, taskBDefinition);

  os_start();
}

void loop() {}
