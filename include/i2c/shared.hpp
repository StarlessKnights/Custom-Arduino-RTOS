#pragma once

#include <cstdint>
#include "task.hpp"

inline constexpr uint8_t I2C_ERR_QUEUE_FULL = 0xFF;        // the queue full
inline constexpr uint8_t I2C_ERR_NOT_ENOUGH_BYTES = 0xFE;  // the bridge read fewer bytes than requested
inline constexpr uint8_t I2C_ERR_NO_DEVICE = 0xFD;         // modulino did not respond
inline constexpr uint8_t I2C_ERR_NOT_READY = 0xFC;         // sensor has no reading yet
inline constexpr uint8_t I2C_ERR_REENTRANT = 0xFB;         // a job tried to submit another request

enum class I2COp : uint8_t { Write, Read, WriteRead, Job };

// runs on the bridge task; returns the request status
using I2CJob = uint8_t (*)(void* arg);

struct I2CRequest {
  uint8_t address;  // address of the I2C device. etc: distance modulino = 0x29
  I2COp op;         // operation type

  const uint8_t* txData;  // pointer to the tx buffer
  uint8_t txLength;       // length of the buffer

  uint8_t* rxData;   // pointer to the rx buffer
  uint8_t rxLength;  // length of the buffer

  I2CJob job;  // only used when op is Job
  void* jobArg;

  volatile uint8_t status;
  volatile bool done;
  TaskControlBlock* caller;
};

inline constexpr uint8_t I2C_QUEUE_SIZE = 8;
inline I2CRequest* i2cQueue[I2C_QUEUE_SIZE];
inline volatile uint8_t qHead = 0;
inline volatile uint8_t qTail = 0;

// sets Wire1 to 400 kHz. only call from the bridge task.
void i2c_use_fast_clock();

// set by the bridge task once it is running, used to wake it
inline TaskControlBlock* i2cBridgeTcb = nullptr;
