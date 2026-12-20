#include <Arduino.h>
#include "task_def.hpp"
#include "os/os.hpp"
#include "shared.hpp"
#include <Wire.h>
#include <Modulino.h>

void setup() {
  Modulino.begin();
  distance.begin();
  pixels.begin();

  os_mutex_init(&i2cMutex);
  os_init();

  os_create_task(taskATCB);
  os_create_task(taskBTCB);

  os_start();
}

void loop() {}
