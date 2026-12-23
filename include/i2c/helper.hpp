#pragma once

#include <cstdint>
#include "shared.hpp"

// both block the calling task until the bridge has finished.
uint8_t i2c_bridge_transact(I2CRequest* request);
uint8_t i2c_bridge_run(I2CJob job, void* arg);

// Runs any callable returning a status on the bridge task, captures included.
template <class F>
uint8_t i2c_bridge_call(F&& fn) {
  using Fn = decltype(&fn);
  return i2c_bridge_run([](void* arg) -> uint8_t { return (*static_cast<Fn>(arg))(); }, &fn);
}
