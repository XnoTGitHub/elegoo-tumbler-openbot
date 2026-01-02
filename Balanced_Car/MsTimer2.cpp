/*
 * MsTimer2.cpp - Nano Every compatible timer library
 * Uses TCB0 (Timer/Counter Type B) for periodic interrupts
 * Compatible API with original MsTimer2
 */

#include "MsTimer2.h"

namespace MsTimer2 {
  unsigned long msecs;
  void (*func)();

  void set(unsigned long ms, void (*f)()) {
    msecs = ms;
    func = f;
  }

  void start() {
    // Use TCB1 instead of TCB0 (TCB0 might be used by Arduino core)
    // Disable TCB1 interrupt
    TCB1.INTCTRL = 0;

    // Set TCB1 to Periodic Interrupt Mode
    TCB1.CTRLB = TCB_CNTMODE_INT_gc;

    // Calculate the compare value for the desired milliseconds
    // F_CPU = 20MHz for Nano Every (default)
    // With CLK_PER/2 prescaler: Timer clock = 10MHz
    // For 1ms: 10000 counts
    // For Xms: X * 10000 counts
    unsigned long counts = msecs * 10000UL;

    // TCB is 16-bit, max value is 65535
    uint8_t prescaler;
    if (counts <= 65535) {
      // Use CLK_PER/2
      prescaler = TCB_CLKSEL_CLKDIV2_gc;
      TCB1.CCMP = counts;
    } else {
      // For longer periods, use CLK_PER/1 and adjust
      prescaler = TCB_CLKSEL_CLKDIV1_gc;
      TCB1.CCMP = (counts <= 131070) ? (counts / 2) : 65535;
    }

    // Set clock source and enable timer
    TCB1.CTRLA = prescaler | TCB_ENABLE_bm;

    // Enable interrupt
    TCB1.INTCTRL = TCB_CAPT_bm;
  }

  void stop() {
    // Disable TCB1
    TCB1.CTRLA = 0;
    TCB1.INTCTRL = 0;
  }
}

// Interrupt Service Routine for TCB1
ISR(TCB1_INT_vect) {
  // Call the user function FIRST
  if (MsTimer2::func) {
    MsTimer2::func();
  }

  // Clear interrupt flag AFTER (important for megaAVR!)
  TCB1.INTFLAGS = TCB_CAPT_bm;
}
