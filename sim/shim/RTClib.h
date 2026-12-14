#pragma once
#include <cstdint>
struct DateTime { uint32_t t = 0; DateTime() = default; DateTime(uint32_t u) : t(u) {} uint32_t unixtime() const { return t; } };
struct RTC_DS3231 { bool begin() { return true; } void adjust(const DateTime &) {} bool lostPower() { return false; } DateTime now() { return DateTime(); } };
