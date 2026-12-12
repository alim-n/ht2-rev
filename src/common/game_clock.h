#pragma once

#include <stdint.h>

namespace ht2 {
// Whole monotonic milliseconds modulo 2^32. Subtract as unsigned values.
uint32_t ticks_ms();
}

// Keep the existing C symbols for the game and its linker aliases.
// Fractional milliseconds since the first call, independent of wall time.
extern "C" double Tsc_Now();
extern "C" int Tsc_Calibrate(int);
