#pragma once

#include <cstdint>
#include "shared.hpp"

uint8_t i2c_bridge_transact(I2CRequest* request);