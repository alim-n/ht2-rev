#include "game_clock.h"
#include "clock_math.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace std::chrono;
    using ht2::detail::whole_ms;
    using ht2::detail::fractional_ms;

    assert(fractional_ms(microseconds(1250)) == 1.25);
    assert(fractional_ms(seconds(2)) == 2000.0);
    assert(whole_ms(microseconds(1999)) == 1);

    const milliseconds wrap(1LL << 32);
    const uint32_t before = whole_ms(wrap - milliseconds(2));
    const uint32_t after = whole_ms(wrap + milliseconds(3));
    assert(before == UINT32_MAX - 1 && after == 3);
    assert(after - before == 5);
    assert(whole_ms(wrap) == 0);

    double last = Tsc_Now();
    assert(last >= 0);
    assert(Tsc_Calibrate(0) == 0);
    assert(Tsc_Calibrate(1) == 0);
    uint32_t tick = ht2::ticks_ms();
    for (int i = 0; i < 1000; ++i) {
        const double now = Tsc_Now();
        const uint32_t next = ht2::ticks_ms();
        // Reduced browser clock resolution can give consecutive equal samples.
        assert(now >= last);
        assert(next - tick < (1u << 31));
        last = now;
        tick = next;
    }
    std::puts("clock tests passed");
}
