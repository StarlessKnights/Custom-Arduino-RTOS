#include <Arduino.h>
#include "tasks.hpp"
#include "os/os.hpp"

void setup() {
  Serial.begin(115200);

  os_init();

  tasks_register();

  os_start();
}

void loop() {}
