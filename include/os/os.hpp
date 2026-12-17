#pragma once

#include "task.hpp"

void os_init();
void os_create_task(TaskControlBlock& tcb, const TaskDefinition& definition);
void os_start();