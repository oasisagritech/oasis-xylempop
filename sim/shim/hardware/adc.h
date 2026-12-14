#pragma once
#include <cstdint>
inline void adc_init() {}
inline void adc_gpio_init(int) {}
inline void adc_select_input(int) {}
inline void adc_set_clkdiv(float) {}
inline void adc_fifo_setup(bool, bool, int, bool, bool) {}
inline void adc_run(bool) {}
inline void adc_fifo_drain() {}
inline uint16_t adc_fifo_get_blocking() { return 0; }
