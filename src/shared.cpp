#include "shared.hpp"

Mutex i2cMutex;
volatile int latestDistanceMm = -1;

ModulinoDistance distance;
ModulinoPixels pixels;
ModulinoBuzzer buzzer;
