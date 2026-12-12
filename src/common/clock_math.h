#pragma once

#include <chrono>
#include <stdint.h>

namespace ht2 {
namespace detail {
template<class Duration>
uint32_t whole_ms(Duration elapsed)
{
    // Narrow only after conversion to whole milliseconds.
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
}

template<class Duration>
double fractional_ms(Duration elapsed)
{
    return std::chrono::duration<double, std::milli>(elapsed).count();
}
}
}
