#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <string>
#include <deque>
typedef bool boolean; typedef uint8_t byte;
#define A0 14
#define A1 15
#define A2 16
#define A3 17
#define PB2 2
#define PB3 3
#define PB4 4
#define HIGH 1
#define LOW 0
extern uint32_t fake_ms;
inline uint32_t millis(){ return fake_ms; }
inline uint32_t micros(){ return fake_ms * 1000UL + 7; }
struct FakeSerial {
  std::deque<char> in; std::string out;
  void begin(uint32_t){}
  int available(){ return (int)in.size(); }
  int read(){ char c = in.front(); in.pop_front(); return c; }
  void print(const char *s){ out += s; }
  void print(char c){ out += c; }
  void print(int v){ out += std::to_string(v); }
  void print(unsigned v){ out += std::to_string(v); }
  void print(long v){ out += std::to_string(v); }
  void print(unsigned long v){ out += std::to_string(v); }
  void println(){ out += "\n"; }
  template<class T> void println(T v){ print(v); println(); }
};
extern FakeSerial Serial;
