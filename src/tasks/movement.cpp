#include "i2c/modulino.hpp"
#include "i2c/shared.hpp"
#include "os/os.hpp"
#include "tasks/shared.hpp"
#include "tasks/tasks.hpp"
#include "util/filter/kalman.hpp"
#include <cmath>

// gyro reports velocity
// accelerometer reports acceleration which can be used to determine the direction of gravity
// fusing those gets a more accurate estimate of the module's tilt

// tuning, in degrees and seconds
static constexpr float Q_ANGLE = 0.001f;   // process noise for the angle
static constexpr float Q_BIAS = 0.003f;    // process noise for the gyro bias
static constexpr float R_MEASURE = 0.03f;  // accelerometer measurement noise

static constexpr uint32_t STALE_SAMPLE_MS = 100;  // samples normally arrive every 10 ms
static constexpr float DEGREES_PER_RADIAN = 57.29578f;

static float wrap_degrees(float angle) {
  return std::remainder(angle, 360.0f);
}

// state is {angle, gyro bias}
using TiltFilter = KalmanFilter<2>;
static constexpr std::size_t ANGLE = 0;

static void predict_tilt(TiltFilter& filter, float gyroRate, float dt) {
  const TiltFilter::Matrix F = {{{1.0f, -dt}, {0.0f, 1.0f}}};
  const TiltFilter::Matrix Q = {{{Q_ANGLE * dt, 0.0f}, {0.0f, Q_BIAS * dt}}};

  filter.predict(F, Q, {gyroRate * dt, 0.0f});
  filter.set_state(ANGLE, wrap_degrees(filter.state()[ANGLE]));
}

static void correct_tilt(TiltFilter& filter, float accelAngle) {
  const float innovation = wrap_degrees(accelAngle - filter.state()[ANGLE]);

  filter.update(innovation, {1.0f, 0.0f}, R_MEASURE);
  filter.set_state(ANGLE, wrap_degrees(filter.state()[ANGLE]));
}

void movement_task_entry() {
  TiltFilter filter;
  uint32_t lastTick = 0;
  uint32_t lastSampleTick = g_ticks;
  bool started = false;

  while (true) {
    // polls that find no sample never reach os_cycle_end(), so they are not counted
    os_cycle_begin();

    Vector3 accel, gyro;
    const uint8_t err = modulino_movement_read(accel, gyro);

    if (err == I2C_ERR_NOT_READY) {
      // only an error once it has gone on too long
      if (g_ticks - lastSampleTick > STALE_SAMPLE_MS) {
        os_set_error(err);
      }

      os_delay(2);  // no new sample yet, one arrives about every 10 ms
      continue;
    }

    if (err != 0) {
      os_set_error(err);
      started = false;
      os_delay(500);  // not plugged in, check again later
      continue;
    }

    os_set_error(0);

    const uint32_t now = g_ticks;
    lastSampleTick = now;
    const float dt = (now - lastTick) / 1000.0f;
    lastTick = now;

    const float accelAngle = std::atan2(accel.y, accel.z) * DEGREES_PER_RADIAN;

    const float total = accel.x * accel.x + accel.y * accel.y + accel.z * accel.z;
    const bool accelUsable = total > 0.8f * 0.8f && total < 1.2f * 1.2f && accel.y * accel.y + accel.z * accel.z > 0.1f;

    if (!started) {
      if (!accelUsable) {
        os_delay(5);
        continue;
      }

      filter.reset({accelAngle, 0.0f});
      started = true;
    } else {
      predict_tilt(filter, gyro.x, dt);

      if (accelUsable) {
        correct_tilt(filter, accelAngle);
      }
    }

    g_tiltDegrees = filter.state()[ANGLE];
    g_tiltUpdates = g_tiltUpdates + 1;

    os_cycle_end();
    os_delay(5);
  }
}
