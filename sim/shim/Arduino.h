// Minimal stand-ins so the sketches can be type-checked on a PC. Not the Arduino core.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define SERIAL_8N1 0
#define FILE_WRITE "w"
template <class T> T min(T a, T b) { return a < b ? a : b; }
template <class T> T max(T a, T b) { return a > b ? a : b; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return 0; }
inline void delay(unsigned long) {}
inline void delayMicroseconds(unsigned) {}
inline int analogRead(int) { return 0; }
inline uint32_t analogReadMilliVolts(int) { return 0; }
inline void analogReadResolution(int) {}
inline void noInterrupts() {}
inline void interrupts() {}
struct String : std::string {
  String() = default;
  String(const char *s) : std::string(s) {}
  String(unsigned long long v) : std::string(std::to_string(v)) {}
  void trim() {}
  long toInt() const { return 0; }
  size_t length() const { return size(); }
};
inline String operator+(const String &a, const char *b) { String r(a); r.append(b); return r; }
inline String operator+(const String &a, const String &b) { String r(a); r.append(b); return r; }
struct HardwareSerial {
  void begin(long, int = 0, int = -1, int = -1) {}
  void setTX(int) {}
  void setRX(int) {}
  void setTimeout(long) {}
  int available() { return 0; }
  int read() { return -1; }
  void write(int) {}
  void println(const char *) {}
  void println(const String &) {}
  String readStringUntil(char) { return String(); }
  template <class... A> int printf(const char *, A...) { return 0; }
};
inline HardwareSerial Serial, Serial1;
