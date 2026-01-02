#include "Ultrasonic.h"

Ultrasonic::Ultrasonic()
{
  state = IDLE;
  distance = MAX_SONAR_DISTANCE;
  distance_valid = false;
  sonar_interval = 1000;  // Default: 1 second
  last_measurement = 0;
  trigger_time = 0;
  echo_start_time = 0;
  state_start_time = 0;
}

void Ultrasonic::init()
{
  pinMode(PIN_TRIGGER, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIGGER, LOW);
}

void Ultrasonic::setSonarInterval(unsigned long interval_ms)
{
  sonar_interval = interval_ms;
}

unsigned int Ultrasonic::getDistance()
{
  return distance;
}

bool Ultrasonic::isEchoHigh()
{
  return digitalRead(PIN_ECHO) == HIGH;
}

bool Ultrasonic::isEchoLow()
{
  return digitalRead(PIN_ECHO) == LOW;
}

void Ultrasonic::startMeasurement()
{
  // Send 10us trigger pulse
  digitalWrite(PIN_TRIGGER, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIGGER, LOW);

  trigger_time = micros();
  state_start_time = micros();
  state = TRIGGER_SENT;
}

void Ultrasonic::processStateMachine()
{
  unsigned long current_time = micros();

  switch(state)
  {
    case IDLE:
      // Check if it's time for a new measurement
      if (millis() - last_measurement >= sonar_interval)
      {
        last_measurement = millis();
        startMeasurement();
      }
      break;

    case TRIGGER_SENT:
      // Wait a bit for echo pin to respond (usually starts within 100us)
      if (current_time - state_start_time > 500)  // 500us timeout
      {
        state = WAITING_FOR_ECHO_HIGH;
        state_start_time = current_time;
      }
      break;

    case WAITING_FOR_ECHO_HIGH:
      if (isEchoHigh())
      {
        // Echo started!
        echo_start_time = micros();
        state = MEASURING;
        state_start_time = micros();
      }
      else if (current_time - state_start_time > ECHO_TIMEOUT)
      {
        // Timeout - no echo received
        distance = MAX_SONAR_DISTANCE;
        distance_valid = false;
        state = DISTANCE_READY;
      }
      break;

    case MEASURING:
      if (isEchoLow())
      {
        // Echo finished - calculate distance
        unsigned long echo_duration = micros() - echo_start_time;
        distance = (unsigned int)(echo_duration * US_TO_CM);

        // Constrain to valid range
        if (distance > MAX_SONAR_DISTANCE || distance < 2)
        {
          distance = MAX_SONAR_DISTANCE;
          distance_valid = false;
        }
        else
        {
          distance_valid = true;
        }

        state = DISTANCE_READY;
      }
      else if (current_time - state_start_time > ECHO_TIMEOUT)
      {
        // Timeout during measurement
        distance = MAX_SONAR_DISTANCE;
        distance_valid = false;
        state = DISTANCE_READY;
      }
      break;

    case DISTANCE_READY:
      // Measurement complete, send data and return to IDLE
      sendSonarReading();
      state = IDLE;
      break;
  }
}

void Ultrasonic::update()
{
  // Non-blocking state machine - call this frequently from main loop
  processStateMachine();
}

void Ultrasonic::sendSonarReading()
{
  // Send in OpenBot format: "s<distance>"
  Serial.print("s");
  Serial.println(distance);
}
