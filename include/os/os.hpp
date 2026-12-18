#pragma once

#include "task.hpp"

void os_init();
uint32_t* os_build_initial_stack(const TaskDefinition& definition);
bool os_create_task(TaskControlBlock& tcb, const TaskDefinition& definition);
void os_start();