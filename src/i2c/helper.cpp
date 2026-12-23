#include "i2c/helper.hpp"
#include "os/os.hpp"
#include "os/scheduler.hpp"
#include <Arduino.h>

uint8_t i2c_bridge_transact(I2CRequest* request) {
  request->done = false;
  request->caller = scheduler.currentTask;

  // disable interrupts to prevent the I2C ISR from running before we block
  __disable_irq();
  uint8_t nextHead = (qHead + 1) % I2C_QUEUE_SIZE;
  if (nextHead == qTail) {
    __enable_irq();
    return I2C_ERR_QUEUE_FULL;  // return queue full code
  }

  i2cQueue[qHead] = request;
  qHead = nextHead;

  scheduler.currentTask->state = TaskState::Waiting;
  __enable_irq();

  // callback to the kernel to proceed
  *(volatile uint32_t*)SCB_ICSR = PENDSVSET_BIT;
  __asm volatile("dsb");
  __asm volatile("isb");

  while (!request->done) {
    __asm volatile("wfi");
  }

  return request->status;
}
