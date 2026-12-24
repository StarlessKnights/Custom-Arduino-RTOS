#include "os/os.hpp"
#include "tasks/shared.hpp"
#include "tasks/tasks.hpp"
#include <Arduino.h>
#include <Servo.h>

static constexpr uint8_t SERVO_PIN = 9;
static constexpr float SERVO_DIRECTION = 1.0f;

static Servo servo;

void servo_task_entry() {
  if (servo.attach(SERVO_PIN) == 0) {
    Serial.println("servo: no free timer");
    return;  // ends this task, the others keep running
  }

  while (true) {
    os_cycle_begin();

    const float degrees = constrain(90.0f + SERVO_DIRECTION * g_tiltDegrees, 0.0f, 180.0f);

    servo.writeMicroseconds(MIN_PULSE_WIDTH + degrees / 180.0f * (MAX_PULSE_WIDTH - MIN_PULSE_WIDTH));

    os_cycle_end();
    os_delay(10);
  }
}
