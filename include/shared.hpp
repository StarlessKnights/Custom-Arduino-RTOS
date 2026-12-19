#pragma once

#include <cstdint>
#include "task.hpp"

struct SharedData {
  volatile uint32_t a;
  volatile uint32_t b;
  volatile uint32_t mismatches;
};

static SharedData shared = {0, 0, 0};
static Mutex sharedMutex;
