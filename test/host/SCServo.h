#pragma once

// Stand-in for the XIAO and ST3215-HS when compiling the motor tests on a PC.
#include <cstdint>
#include <algorithm>
using uint = unsigned int;
using std::min;
using std::clamp;
inline constexpr int INPUT = 0, INPUT_PULLUP = 1, SERIAL_8N1 = 0;
inline uint32_t clock_ms = 0;
inline int pins[32] = {};
inline int encoder = 0, speed_command = 0;
inline bool acknowledge = true;

inline uint32_t millis() { return clock_ms; }
inline void delay(uint32_t ms) { clock_ms += ms; }
inline void pinMode(int pin, int mode) { if (mode == INPUT_PULLUP) pins[pin] = 1; }
inline int digitalRead(int pin) { return pins[pin]; }
inline int analogRead(int pin) { return pins[pin]; }
inline void analogReadResolution(int) {}
inline int constrain(int n, int low, int high) { return clamp(n, low, high); }

struct SerialPort {
  void begin(int, int, int, int) {}
  void println(const char*) {}
};
inline SerialPort Serial, Serial1;

struct SMS_STS {
  SerialPort* pSerial = nullptr;
  int mode = 0;
  int IOTimeOut = 0;
  int Ping(int id) { return id; }
  int ReadMode(int) { return mode; }
  void WheelMode(int) { mode = 1; }
  int ReadPos(int) { return encoder; }
  int WriteSpe(int, int speed, int) {
    if (acknowledge) speed_command = speed;
    return acknowledge;
  }
};
