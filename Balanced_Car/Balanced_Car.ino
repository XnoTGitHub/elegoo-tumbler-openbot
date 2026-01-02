/*
 * ELEGOO Tumbller + OpenBot Integration for Arduino Nano Every
 *
 * Combines:
 * - Balance_Fixed_Every: FLAG-based MPU6050 reading (I2C interrupt-safe)
 * - Balance_Openbot: OpenBot protocol for app control
 *
 * Key Architecture:
 * - Timer ISR (5ms): Sets read_sensor_flag, runs PID control
 * - Main loop: Reads MPU6050 when flag is set (I2C safe!)
 * - Serial: OpenBot commands at 115200 baud
 */

#include <Wire.h>
#include "Motor.h"
#include "Balanced.h"
#include "KalmanFilter.h"
#include "MPU6050.h"
#include "Ultrasonic.h"

// Original Tumbller objects
Timer2 Timer2;
extern Mpu6050 Mpu6050;
extern Motor Motor;
extern Balanced Balanced;
extern KalmanFilter kalmanfilter;

// Ultrasonic sensor
Ultrasonic ultrasonic;

// OpenBot communication
String inputString = "";
bool stringComplete = false;

// OpenBot mode
bool openbot_mode = true;  // true = OpenBot control, false = Demo mode

// OpenBot automatic data sending
unsigned long voltage_interval = 1000;  // ms - interval for sending voltage
unsigned long wheel_interval = 1000;    // ms - interval for sending wheel odometry
unsigned long voltage_time = 0;
unsigned long wheel_time = 0;

// ==================== OPENBOT COMMAND PROCESSING ====================
void ProcessOpenBotCommand(String cmd) {
  cmd.trim();

  // OpenBot Control Command: c<left>,<right>
  // Format: c-255...+255,-255...+255
  if (cmd.startsWith("c")) {
    int comma = cmd.indexOf(',');
    if (comma > 0) {
      int left = cmd.substring(1, comma).toInt();
      int right = cmd.substring(comma + 1).toInt();

      // Convert: OpenBot -255...+255 → Tumbller -100...+100
      // Calculate average speed and turn rate
      int avg_speed = (left + right) / 2;
      int turn_diff = right - left;

      // Scale appropriately
      Balanced.setting_car_speed = map(avg_speed, -255, 255, -100, 100);
      Balanced.setting_turn_speed = map(turn_diff, -510, 510, -100, 100);

      // Constrain
      Balanced.setting_car_speed = constrain(Balanced.setting_car_speed, -100, 100);
      Balanced.setting_turn_speed = constrain(Balanced.setting_turn_speed, -100, 100);
    }
  }
  // Indicator Command: i<left>,<right> (LEDs - optional)
  else if (cmd.startsWith("i")) {
    // Tumbller has no LEDs by default
    // Can be implemented if LEDs are added
  }
  // Stop: s
  else if (cmd == "s") {
    Balanced.Stop();
  }
  // Forward: f<speed> (0-255)
  else if (cmd.startsWith("f")) {
    int speed = cmd.substring(1).toInt();
    int mapped_speed = map(speed, 0, 255, 0, 100);
    Balanced.Forward(constrain(mapped_speed, 0, 100));
  }
  // Backward: b<speed>
  else if (cmd.startsWith("b")) {
    int speed = cmd.substring(1).toInt();
    int mapped_speed = map(speed, 0, 255, 0, 100);
    Balanced.Back(constrain(mapped_speed, 0, 100));
  }
  // Left: l<speed>
  else if (cmd.startsWith("l")) {
    int speed = cmd.substring(1).toInt();
    int mapped_speed = map(speed, 0, 255, 0, 100);
    Balanced.Left(constrain(mapped_speed, 0, 100));
  }
  // Right: r<speed>
  else if (cmd.startsWith("r")) {
    int speed = cmd.substring(1).toInt();
    int mapped_speed = map(speed, 0, 255, 0, 100);
    Balanced.Right(constrain(mapped_speed, 0, 100));
  }
  // Voltage Request/Config (OpenBot App)
  else if (cmd.startsWith("v")) {
    if (cmd.length() > 1) {
      // Set voltage interval: v<interval_ms>
      voltage_interval = cmd.substring(1).toInt();
    } else {
      // Send voltage immediately
      Serial.println("v7.4");  // Static value (no voltage divider installed)
    }
  }
  // Wheel Odometry Request/Config (OpenBot App)
  else if (cmd.startsWith("w")) {
    if (cmd.length() > 1) {
      // Set wheel interval: w<interval_ms>
      wheel_interval = cmd.substring(1).toInt();
    } else {
      // Send wheel odometry immediately
      Serial.print("w");
      Serial.print(Motor::encoder_count_left_a);
      Serial.print(",");
      Serial.println(Motor::encoder_count_right_a);
    }
  }
  // IMU Data (OpenBot App)
  else if (cmd == "m") {
    Serial.print("m");
    Serial.print(kalmanfilter.angle, 2);
    Serial.print(",");
    Serial.print(kalmanfilter.Gyro_x, 2);
    Serial.print(",");
    Serial.println(kalmanfilter.Gyro_z, 2);
  }
  // Sonar Interval (OpenBot App)
  else if (cmd.startsWith("sonar")) {
    unsigned long interval = cmd.substring(5).toInt();
    ultrasonic.setSonarInterval(interval);
  }
  // Status Info - compact
  else if (cmd == "status") {
    Serial.print(F("A:")); Serial.print(kalmanfilter.angle);
    Serial.print(F(" G:")); Serial.print(kalmanfilter.Gyro_x);
    Serial.print(F(" S:")); Serial.print(Balanced.setting_car_speed);
    Serial.print(F(" T:")); Serial.print(Balanced.setting_turn_speed);
    Serial.print(F(" PWM:")); Serial.print(Balanced.pwm_left);
    Serial.print(F(",")); Serial.println(Balanced.pwm_right);
  }
  // PID Tuning - compact without prints
  else if (cmd.startsWith("kp_bal=")) Balanced.kp_balance = cmd.substring(7).toFloat();
  else if (cmd.startsWith("kd_bal=")) Balanced.kd_balance = cmd.substring(7).toFloat();
  else if (cmd.startsWith("kp_spd=")) Balanced.kp_speed = cmd.substring(7).toFloat();
  else if (cmd.startsWith("ki_spd=")) Balanced.ki_speed = cmd.substring(7).toFloat();
  else if (cmd.startsWith("kp_turn=")) Balanced.kp_turn = cmd.substring(8).toFloat();
  else if (cmd.startsWith("kd_turn=")) Balanced.kd_turn = cmd.substring(8).toFloat();
  // Mode Switch - without prints
  else if (cmd == "demo") openbot_mode = false;
  else if (cmd == "openbot") openbot_mode = true;
  // Help - minimized for RAM
  else if (cmd == "help") {
    Serial.println(F("c<L>,<R>|f/b/l/r<N>|s|v[ms]|w[ms]|m|sonar<ms>|status|kp_bal=N|demo|openbot"));
  }
}

// ==================== DEMO MODE (Original Behavior) ====================
void RunDemoMode() {
  static int demo_direction_buf[] = {STOP, FORWARD, BACK, LEFT, LEFT, RIGHT, RIGHT, STOP};
  static unsigned long print_time = 0;
  static int demo_index = 0;

  if (millis() - print_time > 1000) {
    print_time = millis();
    if (demo_index < 8) {
      Balanced.Motion_Control(demo_direction_buf[demo_index++]);
    } else {
      demo_index = 0;  // Loop back
    }
  }
}

// ==================== SETUP ====================
void setup()
{
  // Serial with higher baud rate for OpenBot
  Serial.begin(115200);
  delay(100);

  Serial.println(F("=== Tumbller + OpenBot (Nano Every) ==="));
  delay(100);

  Serial.println(F("1. Motor Pin init..."));
  Motor.Pin_init();
  Serial.println(F("   OK!"));
  delay(100);

  Serial.println(F("2. MPU6050 init..."));
  Wire.begin();
  delay(100);
  Serial.println(F("   Wire started"));

  // Access the global MPU6050 object from Balanced.cpp
  extern MPU6050 MPU6050;
  Serial.println(F("   Calling initialize..."));
  MPU6050.initialize();
  delay(100);
  Serial.println(F("   MPU initialized"));
  Serial.println(F("   OK!"));
  delay(100);

  Serial.println(F("3. Encoder init..."));
  Motor.Encoder_init();
  Serial.println(F("   OK!"));
  delay(100);

  Serial.println(F("4. Timer init..."));
  Timer2.init(TIMER);
  Serial.println(F("   OK!"));
  delay(100);

  Serial.println(F("5. Ultrasonic init..."));
  ultrasonic.init();
  Serial.println(F("   OK!"));
  delay(100);

  Serial.println(F("=== Setup complete! ==="));
  Serial.println(F("OpenBot mode active. Type 'help' for commands."));
  Serial.println(F("Type 'demo' for demo mode, 'openbot' for control mode."));
  delay(500);

  // Send feature string to OpenBot App (informs app about available features)
  // Format: f:<feature1>:<feature2>:...
  // s = Sonar, v = Voltage, w = Wheels
  Serial.println("f:sv:ws:");
}

// ==================== MAIN LOOP ====================
void loop()
{
  static unsigned long print_time = 0;
  static unsigned long loop_count = 0;
  static unsigned long sensor_read_count = 0;
  extern volatile unsigned long isr_count;
  extern volatile bool read_sensor_flag;

  loop_count++;

  // CRITICAL: Read MPU6050 when ISR signals (I2C must be in main loop, not ISR!)
  // This is the FLAG-based approach that makes it work on Nano Every
  if(read_sensor_flag) {
    read_sensor_flag = false;
    Mpu6050.DataProcessing();
    sensor_read_count++;
  }

  // Update ultrasonic sensor (non-blocking state machine)
  ultrasonic.update();

  // Automatic voltage sending (every voltage_interval ms)
  if (millis() - voltage_time >= voltage_interval) {
    Serial.println("v7.4");  // Static value (no voltage divider)
    voltage_time = millis();
  }

  // Automatic wheel odometry sending (every wheel_interval ms)
  if (millis() - wheel_time >= wheel_interval) {
    Serial.print("w");
    Serial.print(Motor::encoder_count_left_a);
    Serial.print(",");
    Serial.println(Motor::encoder_count_right_a);
    wheel_time = millis();
  }

  // Serial command reception
  while (Serial.available()) {
    char inChar = (char)Serial.read();

    // Collect characters until newline
    if (inChar == '\n' || inChar == '\r') {
      if (inputString.length() > 0) {
        stringComplete = true;
      }
    } else {
      inputString += inChar;
    }
  }

  // Process command when complete
  if (stringComplete) {
    ProcessOpenBotCommand(inputString);
    inputString = "";
    stringComplete = false;
  }

  // Mode-dependent behavior
  if (!openbot_mode) {
    // Demo mode: Original Tumbller behavior
    RunDemoMode();
  }
  // In OpenBot mode: Just wait for commands
  // Balance control runs automatically in timer interrupt

  // Print status every 2 seconds (less frequent to reduce serial traffic)
  if(millis() - print_time > 2000)
  {
    print_time = millis();

    Serial.print(F("Loop:"));
    Serial.print(loop_count);
    Serial.print(F(" ISR:"));
    Serial.print(isr_count);
    Serial.print(F(" Sensor:"));
    Serial.print(sensor_read_count);
    Serial.print(F("Hz Angle:"));
    Serial.print(kalmanfilter.angle, 1);
    Serial.print(F(" PWM:"));
    Serial.print((int)Balanced.pwm_left);
    Serial.print(F("/"));
    Serial.println((int)Balanced.pwm_right);

    loop_count = 0;
    isr_count = 0;
    sensor_read_count = 0;
  }
}
