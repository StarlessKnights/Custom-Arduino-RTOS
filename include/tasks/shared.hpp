#pragma once

#include <cstdint>

inline volatile float g_tiltDegrees = 0.0f;
inline volatile uint32_t g_tiltUpdates = 0;  // written by the movement task only
