#pragma once
#include <cstdint>
struct adc_hw_t { uint32_t fcs; };
inline adc_hw_t adc_hw_instance{0};
inline adc_hw_t *adc_hw = &adc_hw_instance;
