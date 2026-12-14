#pragma once
#include <cstdint>
enum { clk_adc = 0 };
inline uint32_t clock_get_hz(int) { return 48000000u; }
