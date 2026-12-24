#include "i2c/modulino.hpp"
#include "i2c/helper.hpp"
#include "i2c/shared.hpp"
#include <Arduino.h>
#include <Arduino_Modulino.h>
#include <cmath>

// everything in the job lambdas runs on the bridge task, which is what makes it safe to
// share these objects and Wire1 without a lock.

static ModulinoButtons buttons;
static ModulinoJoystick joystick;
static ModulinoKnob knob;
static ModulinoBuzzer buzzer;
static ModulinoVibro vibro;
static ModulinoPixels pixelStrip;
static ModulinoOptoRelay optoRelay;
static ModulinoLatchRelay latchRelay;
static ModulinoDistance distance;
static ModulinoMovement movement;
static ModulinoThermo thermo;
static ModulinoPressure pressure;
static ModulinoLight light;

static bool responds(uint8_t address) {
  Wire1.beginTransmission(address);
  return Wire1.endTransmission() == 0;
}

// for devices whose address the library discovers. ready is cleared when the device goes
// missing so that it gets initialised again after being plugged back in.
template <class Device, class Fn>
static uint8_t with_module(Device& device, bool& ready, Fn&& fn) {
  return i2c_bridge_call([&]() -> uint8_t {
    if (ready) {
      ready = responds(device.getAddress());
    } else {
      ready = device.begin();
      i2c_use_fast_clock();
    }

    return ready ? fn() : I2C_ERR_NO_DEVICE;
  });
}

// for sensors driven by a vendor library, where the address is fixed. Always check that the
// sensor is there first: ST's distance driver retries forever if it is not.
template <class Device, class Fn>
static uint8_t with_sensor(Device& device, bool& ready, uint8_t address, Fn&& fn) {
  return i2c_bridge_call([&]() -> uint8_t {
    if (!responds(address)) {
      ready = false;
      return I2C_ERR_NO_DEVICE;
    }

    if (!ready) {
      ready = device.begin();
      i2c_use_fast_clock();
    }

    return ready ? fn() : I2C_ERR_NO_DEVICE;
  });
}

static bool buttonsReady, joystickReady, knobReady, buzzerReady, vibroReady, pixelsReady;
static bool optoReady, latchReady, distanceReady, movementReady, thermoReady, pressureReady, lightReady;

uint8_t modulino_buttons_read(bool& a, bool& b, bool& c) {
  return with_module(buttons, buttonsReady, [&]() -> uint8_t {
    buttons.update();

    a = buttons.isPressed(0);
    b = buttons.isPressed(1);
    c = buttons.isPressed(2);

    return 0;
  });
}

uint8_t modulino_buttons_set_leds(bool a, bool b, bool c) {
  return with_module(buttons, buttonsReady, [&]() -> uint8_t {
    buttons.setLeds(a, b, c);

    return 0;
  });
}

uint8_t modulino_joystick_read(int8_t& x, int8_t& y, bool& pressed) {
  return with_module(joystick, joystickReady, [&]() -> uint8_t {
    joystick.update();

    x = joystick.getX();
    y = joystick.getY();
    pressed = joystick.isPressed();

    return 0;
  });
}

uint8_t modulino_knob_read(int16_t& position, bool& pressed) {
  return with_module(knob, knobReady, [&]() -> uint8_t {
    position = knob.get();
    pressed = knob.isPressed();

    return 0;
  });
}

uint8_t modulino_knob_set(int16_t position) {
  return with_module(knob, knobReady, [&]() -> uint8_t {
    knob.set(position);

    return 0;
  });
}

uint8_t modulino_buzzer_tone(uint32_t frequencyHz, uint32_t durationMs) {
  return with_module(buzzer, buzzerReady, [&]() -> uint8_t {
    buzzer.tone(frequencyHz, durationMs);

    return 0;
  });
}

uint8_t modulino_buzzer_stop() {
  return with_module(buzzer, buzzerReady, [&]() -> uint8_t {
    buzzer.noTone();

    return 0;
  });
}

uint8_t modulino_vibro_on(uint32_t durationMs) {
  return with_module(vibro, vibroReady, [&]() -> uint8_t {
    vibro.on(durationMs);

    return 0;
  });
}

uint8_t modulino_vibro_off() {
  return with_module(vibro, vibroReady, [&]() -> uint8_t {
    vibro.off();

    return 0;
  });
}

uint8_t modulino_pixels_show(const PixelColor (&pixels)[MODULINO_PIXEL_COUNT], uint8_t brightnessPercent) {
  return with_module(pixelStrip, pixelsReady, [&]() -> uint8_t {
    for (uint8_t i = 0; i < MODULINO_PIXEL_COUNT; i++) {
      pixelStrip.set(i, pixels[i].r, pixels[i].g, pixels[i].b, brightnessPercent);
    }

    pixelStrip.show();
    return 0;
  });
}

uint8_t modulino_opto_relay_set(bool on) {
  return with_module(optoRelay, optoReady, [&]() -> uint8_t {
    on ? optoRelay.on() : optoRelay.off();

    return 0;
  });
}

uint8_t modulino_opto_relay_read(bool& on) {
  return with_module(optoRelay, optoReady, [&]() -> uint8_t {
    on = optoRelay.getStatus();

    return 0;
  });
}

uint8_t modulino_latch_relay_set(bool on) {
  return with_module(latchRelay, latchReady, [&]() -> uint8_t {
    on ? latchRelay.set() : latchRelay.reset();

    return 0;
  });
}

uint8_t modulino_latch_relay_read(int& state) {
  return with_module(latchRelay, latchReady, [&]() -> uint8_t {
    state = latchRelay.getStatus();

    return 0;
  });
}

uint8_t modulino_distance_read(float& millimetres) {
  return with_sensor(distance, distanceReady, 0x29, [&]() -> uint8_t {
    // available() reports 0 mm before the first measurement arrives
    if (!distance.available() || distance.get() <= 0) {
      return I2C_ERR_NOT_READY;
    }

    millimetres = distance.get();
    return 0;
  });
}

uint8_t modulino_movement_read(Vector3& acceleration, Vector3& gyro) {
  return with_sensor(movement, movementReady, 0x6A, [&]() -> uint8_t {
    if (!movement.available() || !movement.update()) {
      return I2C_ERR_NOT_READY;
    }

    acceleration = {movement.getX(), movement.getY(), movement.getZ()};
    gyro = {movement.getRoll(), movement.getPitch(), movement.getYaw()};

    return 0;
  });
}

uint8_t modulino_thermo_read(float& celsius, float& humidityPercent) {
  // two hardware revisions: HS300x at 0x44, SHT31 at 0x45
  uint8_t address = 0x44;

  i2c_bridge_call([&]() -> uint8_t {
    if (!responds(address)) {
      address = 0x45;
    }

    return 0;
  });

  return with_sensor(thermo, thermoReady, address, [&]() -> uint8_t {
    float t = thermo.getTemperature();
    float h = thermo.getHumidity();

    if (std::isnan(t) || std::isnan(h)) {
      return I2C_ERR_NOT_READY;
    }

    celsius = t;
    humidityPercent = h;

    return 0;
  });
}

uint8_t modulino_pressure_read(float& kilopascals, float& celsius) {
  return with_sensor(pressure, pressureReady, 0x5C, [&]() -> uint8_t {
    kilopascals = pressure.getPressure();
    celsius = pressure.getTemperature();

    return 0;
  });
}

uint8_t modulino_light_read(PixelColor& color, int& lux, int& infrared) {
  return with_sensor(light, lightReady, 0x53, [&]() -> uint8_t {
    if (!light.update()) {
      return I2C_ERR_NOT_READY;
    }

    const uint32_t rgb = light.getColor();  // packed as 0xRRGGBB00
    color = {static_cast<uint8_t>(rgb >> 24), static_cast<uint8_t>(rgb >> 16), static_cast<uint8_t>(rgb >> 8)};
    lux = light.getLux();
    infrared = light.getIR();

    return 0;
  });
}
