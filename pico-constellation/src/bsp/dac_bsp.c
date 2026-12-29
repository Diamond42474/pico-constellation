#include "dac_bsp.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "c-logger.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

// The new transmitter board replaces the AD9833 with a PWM pin followed by a
// two-pole IIR/RC filter. A 250 kHz PWM carrier is chopped; the filter removes
// the carrier and the duty cycle sets the amplitude of the resulting sine.
//
// The duty cycle is updated from a sine lookup table at PWM_UPDATE_HZ. The
// PWM compare register is double buffered, so an update is applied on a carrier
// boundary rather than mid-pulse.
// GPIO 14 sits in PWM slice 7, the same slice as the PTT pin on GPIO 15.
// The PTT stays a plain GPIO output, so only channel A is used for the DAC.
#define PWM_PIN             14             // GPIO 14, same pin as the PWM test bench
#define PWM_WRAP            255u          // 8-bit PWM resolution
#define PWM_CARRIER_HZ      250000.0f     // PWM carrier, well above the filter cutoff
#define PWM_UPDATE_HZ       100000.0f     // sine sample/update rate
#define LUT_SIZE            1024u
#define LUT_MASK            (LUT_SIZE - 1u)
#define DAC_MAX_FREQ_HZ     20000.0f      // below the update-rate Nyquist limit

#define PI_F 3.14159265358979323846f

static uint8_t sine_lut[LUT_SIZE];
static volatile uint32_t phase_accum;      // 16.16 fixed point, in LUT units
static volatile uint32_t phase_increment;  // LUT units per update, 16.16 fixed point
static repeating_timer_t update_timer;
static bool initialized;

static void build_sine_lut(void)
{
    for (uint32_t i = 0; i < LUT_SIZE; i++) {
        float angle = (2.0f * PI_F * (float)i) / (float)LUT_SIZE;
        float sine = sinf(angle);

        // Map [-1, 1] to [0, 255]; 127/128 is the 50% duty idle point.
        uint32_t value = (uint32_t)((sine * 0.5f + 0.5f) * 255.0f + 0.5f);
        sine_lut[i] = (uint8_t)value;
    }
}

static bool update_callback(repeating_timer_t *rt)
{
    (void)rt;

    uint32_t increment = phase_increment;
    if (increment == 0) {
        // Silence: the tone setter has already driven the pin low.
        return true;
    }

    phase_accum += increment;
    uint32_t index = (phase_accum >> 16) & LUT_MASK;
    pwm_set_gpio_level(PWM_PIN, sine_lut[index]);
    return true;
}

static void set_silence(void)
{
    // Keep the phase counter and the pin consistent against the update ISR.
    uint32_t interrupts = save_and_disable_interrupts();
    phase_increment = 0;
    pwm_set_gpio_level(PWM_PIN, 0);
    restore_interrupts(interrupts);
}

int dac_bsp_init(void)
{
    if (initialized) {
        return 0;
    }

    build_sine_lut();

    gpio_set_function(PWM_PIN, GPIO_FUNC_PWM);

    uint slice = pwm_gpio_to_slice_num(PWM_PIN);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_wrap(&config, PWM_WRAP);

    uint32_t sys_clock = clock_get_hz(clk_sys);
    float clock_div = (float)sys_clock /
                      (PWM_CARRIER_HZ * (float)(PWM_WRAP + 1u));
    if (clock_div < 1.0f) {
        LOG_ERROR("System clock %lu Hz is too low for a %.0f Hz PWM carrier",
                 (unsigned long)sys_clock, (int)PWM_CARRIER_HZ);
        return -1;
    }
    pwm_config_set_clkdiv(&config, clock_div);

    pwm_init(slice, &config, true);
    pwm_set_gpio_level(PWM_PIN, 0);

    phase_accum = 0;
    phase_increment = 0;

    if (!add_repeating_timer_us(-1000000.0f / PWM_UPDATE_HZ, update_callback, NULL, &update_timer)) {
        LOG_ERROR("Failed to start PWM DAC update timer");
        return -1;
    }

    initialized = true;
    LOG_INFO("PWM DAC initialized: %d Hz carrier, %d Hz update, 8-bit duty",
             (int)PWM_CARRIER_HZ, (int)PWM_UPDATE_HZ);
    return 0;
}

int dac_bsp_task(void)
{
    // The PWM and the update timer run in hardware/interrupt context.
    return 0;
}

int dac_bsp_set_tone(float frequency)
{
    if (!initialized) {
        if (dac_bsp_init() != 0) {
            return -1;
        }
    }

    if (!isfinite(frequency) || frequency <= 0.0f) {
        // Stop: drive the pin low and stop advancing the phase.
        set_silence();
        return 0;
    }

    if (frequency > DAC_MAX_FREQ_HZ) {
        LOG_WARN("Tone frequency %.1f Hz exceeds %.1f Hz; clamping",
                 frequency, DAC_MAX_FREQ_HZ);
        frequency = DAC_MAX_FREQ_HZ;
    }

    // LUT units per update in 16.16 fixed point. The phase accumulator is
    // intentionally left alone so a frequency change does not jump phase.
    float increments_per_update = (frequency * (float)LUT_SIZE) / PWM_UPDATE_HZ;
    uint32_t increment = (uint32_t)(increments_per_update * 65536.0f + 0.5f);
    if (increment == 0) {
        increment = 1; // Never stall on a very small positive frequency.
    }

    uint32_t interrupts = save_and_disable_interrupts();
    phase_increment = increment;
    restore_interrupts(interrupts);
    return 0;
}