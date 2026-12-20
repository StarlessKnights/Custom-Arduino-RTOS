#include <Arduino.h>
#include "tasks.hpp"
#include "os/os.hpp"
#include "shared.hpp"
#include <Wire.h>
#include <Modulino.h>

void setup() {
  Modulino.begin();
  distance.begin();
  pixels.begin();
  buzzer.begin();

  os_mutex_init(&i2cMutex);
  os_init();

  tasks_register();

  os_start();
}

void loop() {}
