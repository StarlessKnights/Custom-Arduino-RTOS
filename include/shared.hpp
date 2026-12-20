#pragma once

#include <Modulino.h>
#include "task.hpp"

extern Mutex i2cMutex;
extern volatile int latestDistanceMm;

extern ModulinoDistance distance;
extern ModulinoPixels pixels;
extern ModulinoBuzzer buzzer;
