#include "i2c/shared.hpp"
#include "os/os.hpp"
#include "os/scheduler.hpp"
#include "tasks/tasks.hpp"
#include <Arduino.h>
#include <Arduino_Modulino.h>
#include <Wire.h>

void i2c_use_fast_clock() {
  Wire1.setClock(400000);
  __increaseI2CPriority();  // setClock reopens the peripheral, so raise its interrupt priority again
}

static uint8_t run_transaction(const I2CRequest& req) {
  uint8_t err = 0;

  if (req.op == I2COp::Write || req.op == I2COp::WriteRead) {
    Wire1.beginTransmission(req.address);
    Wire1.write(req.txData, req.txLength);
    err = Wire1.endTransmission(req.op == I2COp::Write);  // if Write then stop if WriteRead then no stop
  }

  if (err == 0 && (req.op == I2COp::Read || req.op == I2COp::WriteRead)) {
    uint8_t got = Wire1.requestFrom(req.address, req.rxLength);
    for (uint8_t i = 0; i < got && i < req.rxLength; i++) {
      req.rxData[i] = Wire1.read();
    }

    if (got < req.rxLength) {
      err = I2C_ERR_NOT_ENOUGH_BYTES;  // not enough bytes read
    }
  }

  return err;
}

void i2cbridge_task_entry() {
  i2cBridgeTcb = scheduler.currentTask;
  Modulino.begin(Wire1);  // also starts Wire1
  i2c_use_fast_clock();

  while (true) {
    // prevent preemption while we are checking the queue
    __disable_irq();

    // if queue empty, sleep until a submitter wakes us
    if (qTail == qHead) {
      scheduler.currentTask->state = TaskState::Waiting;

      __enable_irq();

      *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
      __asm volatile("dsb");
      __asm volatile("isb");
      continue;
    }

    I2CRequest* req = i2cQueue[qTail];
    qTail = (qTail + 1) % I2C_QUEUE_SIZE;

    // now that we've checked the queue, allow preemption.
    __enable_irq();

    os_cycle_begin();
    req->status = req->op == I2COp::Job ? req->job(req->jobArg) : run_transaction(*req);

    // req lives on the caller's stack, so don't touch it once the caller can run
    __disable_irq();
    req->done = true;
    if (req->caller != nullptr) {
      req->caller->state = TaskState::Ready;
    }

    __enable_irq();
    os_cycle_end();
    *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
  }
}
