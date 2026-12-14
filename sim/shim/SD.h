#pragma once
#include "Arduino.h"
struct File { explicit operator bool() const { return true; } bool println(const char *) { return true; } void flush() {} void close() {} int getWriteError() { return 0; } };
struct SDClass { bool begin(int) { return true; } bool exists(const char *) { return false; } File open(const char *, const char *) { return File(); } };
inline SDClass SD;
