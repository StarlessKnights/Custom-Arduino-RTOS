#pragma once

#include <cstdint>
#include "task.hpp"

inline constexpr uint8_t I2C_ERR_QUEUE_FULL = 0xFF;
inline constexpr uint8_t I2C_ERR_NOT_ENOUGH_BYTES = 0xFE;

enum class I2COp : uint8_t { Write, Read, WriteRead };

struct I2CRequest {
  uint8_t address;  // address of the I2C device. etc: distance modulino = 0x29
  I2COp op;         // operation type

  const uint8_t* txData;  // pointer to the tx buffer
  uint8_t txLength;       // length of the buffer

  uint8_t* rxData;   // pointer to the rx buffer
  uint8_t rxLength;  // length of the buffer

  volatile uint8_t status;
  volatile bool done;
  TaskControlBlock* caller;
};

inline constexpr uint8_t I2C_QUEUE_SIZE = 8;
inline I2CRequest* i2cQueue[I2C_QUEUE_SIZE];
inline volatile uint8_t qHead = 0;
inline volatile uint8_t qTail = 0;
