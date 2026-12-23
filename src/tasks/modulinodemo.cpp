#include "i2c/modulino.hpp"
#include "os/os.hpp"
#include "tasks/tasks.hpp"

void modulino_demo_task_entry() {
  bool wasPressed = false;

  while (true) {
    bool a = false, b = false, c = false;
    if (modulino_buttons_read(a, b, c) != 0) {
      os_delay(500);  // not plugged in, check again later
      continue;
    }

    const bool pressed = a || b || c;

    if (pressed && !wasPressed) {
      modulino_buzzer_tone(a ? 440 : b ? 660 : 880, 150);
      modulino_buttons_set_leds(a, b, c);
    } else if (!pressed && wasPressed) {
      modulino_buttons_set_leds(false, false, false);
    }

    wasPressed = pressed;

    os_delay(20);
  }
}
