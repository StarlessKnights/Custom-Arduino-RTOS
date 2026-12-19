#pragma once

#include <Modulino.h>
#include "task.hpp"

static Mutex i2cMutex;
static volatile int latestDistanceMm = -1;

ModulinoDistance distance;
ModulinoPixels pixels;
