#ifndef _ULTRASONIC_H
#define _ULTRASONIC_H

#include <Arduino.h>

class Ultrasonic
{
  public:
    Ultrasonic();

    void init();
    void update();  // Call this in main loop

    unsigned int getDistance();  // Get current distance in cm
    void sendSonarReading();     // Send to OpenBot app

    // Configuration
    void setSonarInterval(unsigned long interval_ms);

  private:
    // Pin definitions (same as ELEGOO Tumbller)
    #define PIN_TRIGGER 11
    #define PIN_ECHO A3

    // Constants
    static const unsigned int MAX_SONAR_DISTANCE = 300;  // cm
    static const float US_TO_CM = 0.017;  // Speed of sound: 340m/s / 2
    static const unsigned long ECHO_TIMEOUT = 30000;  // 30ms max wait (= ~500cm)

    // State machine states
    enum SonarState {
      IDLE,
      TRIGGER_SENT,
      WAITING_FOR_ECHO_HIGH,
      MEASURING,
      DISTANCE_READY
    };

    SonarState state;

    // Timing variables
    unsigned long sonar_interval;      // How often to measure (ms)
    unsigned long last_measurement;    // Last measurement start time
    unsigned long trigger_time;        // When trigger was sent
    unsigned long echo_start_time;     // When echo went HIGH
    unsigned long state_start_time;    // For timeout detection

    // Distance data
    unsigned int distance;             // Current distance in cm
    bool distance_valid;               // Is current reading valid?

    // Internal methods
    void startMeasurement();
    void processStateMachine();
    bool isEchoHigh();
    bool isEchoLow();
};

#endif
