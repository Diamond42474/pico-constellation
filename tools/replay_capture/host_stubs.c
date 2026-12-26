#include <stdint.h>
#include <time.h>

static uint64_t fake_us = 0;

uint64_t time_bsp_get_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    fake_us = (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)ts.tv_nsec / 1000ull;
    return fake_us;
}

int time_bsp_init(void) { return 0; }
uint64_t time_bsp_get_ms(void) { return time_bsp_get_us() / 1000ull; }
