#pragma once

#include "task.hpp"

void movement_task_entry();
void servo_task_entry();
void telemetry_task_entry();

const TaskControlBlock& movement_tcb();
void i2cbridge_task_entry();
