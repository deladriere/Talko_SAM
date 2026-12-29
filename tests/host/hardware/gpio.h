#pragma once
#include <stdint.h>
inline uint32_t pins = ~0u;
inline bool gpio_get(unsigned pin) { return pins & (1u << pin); }
inline uint32_t gpio_get_all() { return pins; }
inline void pinMode(unsigned,int) {}
inline int digitalRead(unsigned pin) { return gpio_get(pin); }
inline void digitalWrite(unsigned,int) {}
inline void analogReadResolution(int) {}
inline int analogRead(unsigned) { return 2048; }
inline void delay(int) {}
inline unsigned micros() { static unsigned now=0; return now+=5000; }
inline unsigned digitalPinToInterrupt(unsigned pin) { return pin; }
inline void attachInterrupt(unsigned,void(*)(),int) {}
inline long random(long lo,long hi) { return lo + random(hi-lo); }
constexpr int LOW=0, CHANGE=1, OUTPUT=2, INPUT_PULLUP=3;
#define PICO_NO_HARDWARE 1
constexpr int pio0=0, ws2812_program=0;
inline unsigned pio_add_program(int,const int*) { return 0; }
inline void ws2812_program_init(int,unsigned,unsigned,unsigned,unsigned,bool) {}
inline void pio_sm_put_blocking(int,unsigned,unsigned) {}
