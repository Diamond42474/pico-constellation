#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <time.h>

/*
 * Host stand-in for the Pico HAL time source. The decoder itself does not
 * depend on real time for sample playback; this only satisfies the linker for
 * time_utils.c.
 */
uint64_t time_bsp_get_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)ts.tv_nsec / 1000ull;
}

int time_bsp_init(void) { return 0; }

uint64_t time_bsp_get_ms(void)
{
    return time_bsp_get_us() / 1000ull;
}