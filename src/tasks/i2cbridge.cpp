#include "i2c/shared.hpp"
#include "os/os.hpp"
#include "tasks/tasks.hpp"
#include <Arduino.h>
#include <Wire.h>

void i2cbridge_task_entry() {
  Wire1.begin();

  while (true) {
    // prevent preemption while we are checking the queue
    __disable_irq();

    // if queue empty, then keep it going
    if (qTail == qHead) {
      __enable_irq();
      os_delay(1);
      continue;
    }

    I2CRequest* req = i2cQueue[qTail];
    qTail = (qTail + 1) % I2C_QUEUE_SIZE;

    // now that we've checked the queue, allow preemption.
    __enable_irq();

    uint8_t err = 0;
    if (req->op == I2COp::Write || req->op == I2COp::WriteRead) {
      Wire1.beginTransmission(req->address);
      Wire1.write(req->txData, req->txLength);
      err = Wire1.endTransmission(req->op == I2COp::Write);  // if Write then stop if WriteRead then no stop
    }

    if (err == 0 && (req->op == I2COp::Read || req->op == I2COp::WriteRead)) {
      uint8_t got = Wire1.requestFrom(req->address, req->rxLength);
      for (uint8_t i = 0; i < got && i < req->rxLength; i++) {
        req->rxData[i] = Wire1.read();
      }

      if (got < req->rxLength) {
        err = I2C_ERR_NOT_ENOUGH_BYTES;  // not enough bytes read
      }
    }

    req->status = err;
    req->done = true;

    if (req->caller != nullptr) {
      __disable_irq();

      req->caller->state = TaskState::Ready;

      __enable_irq();
      *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
    }
  }
}
