#pragma once

#include <cstdint>

// each call blocks until the bridge has run it and returns 0 on success, or an I2C_ERR_* code.
// devices are initialised on first use. output arguments are only written on success.

struct PixelColor {
  uint8_t r, g, b;
};
inline constexpr uint8_t MODULINO_PIXEL_COUNT = 8;

struct Vector3 {
  float x, y, z;
};

// inputs
uint8_t modulino_buttons_read(bool& a, bool& b, bool& c);
uint8_t modulino_buttons_set_leds(bool a, bool b, bool c);
uint8_t modulino_joystick_read(int8_t& x, int8_t& y, bool& pressed);
uint8_t modulino_knob_read(int16_t& position, bool& pressed);
uint8_t modulino_knob_set(int16_t position);

// outputs
uint8_t modulino_buzzer_tone(uint32_t frequencyHz, uint32_t durationMs);
uint8_t modulino_buzzer_stop();
uint8_t modulino_vibro_on(uint32_t durationMs);  // returns without waiting for the vibration to end
uint8_t modulino_vibro_off();
uint8_t modulino_pixels_show(const PixelColor (&pixels)[MODULINO_PIXEL_COUNT], uint8_t brightnessPercent);
uint8_t modulino_opto_relay_set(bool on);
uint8_t modulino_opto_relay_read(bool& on);
uint8_t modulino_latch_relay_set(bool on);
uint8_t modulino_latch_relay_read(int& state);  // 1 on, 0 off, -1 unknown

// sensors
// The library keeps the last distance, so a repeated value may not be a new measurement.
uint8_t modulino_distance_read(float& millimetres);
uint8_t modulino_movement_read(Vector3& acceleration, Vector3& gyro);
uint8_t modulino_thermo_read(float& celsius, float& humidityPercent);
uint8_t modulino_pressure_read(float& kilopascals, float& celsius);
uint8_t modulino_light_read(PixelColor& color, int& lux, int& infrared);
