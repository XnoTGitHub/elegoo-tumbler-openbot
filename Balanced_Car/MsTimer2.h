/*
 * MsTimer2.h - Nano Every compatible timer library
 * Replacement for original MsTimer2 using TCB0
 * Compatible API for Arduino Nano Every (ATmega4809)
 */

#ifndef MsTimer2_h
#define MsTimer2_h

#include <Arduino.h>

namespace MsTimer2 {
  extern unsigned long msecs;
  extern void (*func)();

  void set(unsigned long ms, void (*f)());
  void start();
  void stop();
}

#endif
