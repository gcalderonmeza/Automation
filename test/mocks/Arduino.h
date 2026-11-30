#pragma once
#include <stdint.h>
#include <string>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>

// ── Basic Arduino types ───────────────────────────────────────────────────
typedef bool     boolean;
using    String = std::string;

// Pull std::abs / std::isnan into the global namespace so sensor code that
// calls bare abs() / isnan() on floats gets the right overload.
using std::abs;
using std::isnan;

// ── Pin / level constants ─────────────────────────────────────────────────
#define HIGH         1
#define LOW          0
#define INPUT        0
#define OUTPUT       1
#define INPUT_PULLUP 2

// Interrupt mode constants
#define RISING  1
#define FALLING 2
#define CHANGE  3

// F() stores strings in flash on AVR/ESP; on native it is a no-op.
#define F(x) (x)

// Common XIAO / Arduino pin aliases used in test files
#ifndef D0
#define D0  0
#define D1  1
#define D2  2
#define D3  3
#define D4  4
#define D5  5
#define D6  6
#define D7  7
#define D8  8
#define D9  9
#define D10 10
#define A0  14
#define A1  15
#define A2  16
#define A3  17
#endif

// ── Controllable mock state (defined once per test binary) ────────────────
// Each test file that includes this header must define these:
//   uint32_t  _mock_millis = 0;
//   int       _mock_analog[256] = {};
//   MockSerial Serial;
extern uint32_t  _mock_millis;
extern int       _mock_analog[256];

inline uint32_t millis()                  { return _mock_millis; }
inline void     advance_time(uint32_t ms) { _mock_millis += ms; }
inline int      analogRead(int pin)       { return _mock_analog[pin]; }
inline void     set_analog(int pin, int val) { _mock_analog[pin] = val; }
inline int      digitalRead(int /*pin*/)  { return LOW; }

inline void digitalWrite(int /*pin*/, int /*val*/) {}
inline void pinMode(int /*pin*/, int /*mode*/)     {}
inline void delay(unsigned long /*ms*/)            {}
inline void tone(int /*pin*/, int /*freq*/)        {}
inline void noTone(int /*pin*/)                    {}

// Interrupt stubs
inline void attachInterrupt(uint8_t /*pin*/, void (*)(), int /*mode*/) {}
inline void detachInterrupt(uint8_t /*pin*/)                           {}
inline int  digitalPinToInterrupt(int pin)                             { return pin; }
inline void noInterrupts() {}
inline void interrupts()   {}

// ── Arduino math helpers ──────────────────────────────────────────────────
inline long map(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// dtostrf is an AVR stdlib function; on native we implement it via sprintf.
inline char* dtostrf(double val, int width, unsigned char prec, char* buf) {
    sprintf(buf, "%*.*f", width, (int)prec, val);
    return buf;
}

// itoa is not C++ standard; provide it when the host doesn't have it.
#ifndef _ITOA_DEFINED
#define _ITOA_DEFINED
inline char* itoa(int value, char* str, int base) {
    if      (base == 16) sprintf(str, "%x", value);
    else if (base == 8)  sprintf(str, "%o", value);
    else                 sprintf(str, "%d", value);
    return str;
}
#endif

// ── Minimal Serial mock ───────────────────────────────────────────────────
struct MockSerial {
    template<typename T> void print(T)   {}
    template<typename T> void println(T) {}
};
extern MockSerial Serial;
