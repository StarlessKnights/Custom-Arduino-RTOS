#pragma once

#include <Modulino.h>
#include "task.hpp"

// Defined in src/shared.cpp
extern Mutex i2cMutex;
extern volatile int latestDistanceMm;

extern ModulinoDistance distance;
extern ModulinoPixels pixels;
