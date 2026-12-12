#include "game_clock.h"
#include "clock_math.h"

namespace {
using Clock = std::chrono::steady_clock;
}

uint32_t ht2::ticks_ms()
{
    // Keep the clock's epoch here. Some callers seed random generators
    // from the first sample.
    return detail::whole_ms(Clock::now().time_since_epoch());
}

// [FUN_603ec0]
extern "C" double Tsc_Now()
{
    // Subtract before converting so long system uptimes don't cost precision.
    static const auto origin = Clock::now();
    return ht2::detail::fractional_ms(Clock::now() - origin);
}

// [FUN_603f30] Called from Timer_Calibrate. The clock needs no calibration.
extern "C" int Tsc_Calibrate(int)
{
    return 0;
}
