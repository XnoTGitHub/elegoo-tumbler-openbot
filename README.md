# ELEGOO Tumbller + OpenBot Integration

Self-balancing robot based on ELEGOO Tumbller V1.1 with full OpenBot protocol support for smartphone control.

## Demo Video

[![Demo Video](https://img.youtube.com/vi/mthSokrsa4k/maxresdefault.jpg)](https://youtu.be/mthSokrsa4k)

*Click to watch the robot in action!*

## Overview

This project combines the ELEGOO Tumbller self-balancing car with the [OpenBot](https://www.openbot.org/) smartphone app protocol, enabling:

- **Smartphone Control**: Drive the robot using the OpenBot Android/iOS app via Bluetooth
- **Real-time Sensor Data**: Sonar distance, wheel odometry, IMU data streaming to your phone
- **Self-Balancing**: PID-controlled balance system with Kalman filter
- **Arduino Nano Every Compatible**: Optimized for the Nano Every's unique interrupt handling

## Features

### Core Functionality
- ✅ **Triple-loop PID control** (Balance, Speed, Steering)
- ✅ **MPU6050 IMU** with Kalman filter for stable angle estimation
- ✅ **OpenBot protocol** compatible (control commands, sensor data streaming)
- ✅ **HC-SR04 Ultrasonic sensor** for distance measurement (non-blocking)
- ✅ **Wheel encoders** for odometry and speed control

### OpenBot Integration
- ✅ Control commands: `c<left>,<right>` for differential drive
- ✅ Sensor streaming: Distance (sonar), Wheels (odometry), IMU (angle, gyro)
- ✅ Configurable update rates for all sensors
- ✅ Feature discovery: App auto-detects available sensors
- ✅ Bluetooth serial communication (115200 baud)

### Technical Highlights
- **Non-blocking sensor reads**: State-machine based ultrasonic measurement
- **FLAG-based MPU6050 reading**: Solves Arduino Nano Every I2C interrupt issues
- **5ms control loop**: 200Hz PID update rate for stable balancing
- **Collision-free timing**: Sensor data transmission prioritizes balance control

## Hardware Requirements

### Main Components
- ELEGOO Tumbller V1.1 Self-Balancing Car Kit
- Arduino Nano Every (or compatible ATmega4809 board)
- MPU6050 Gyroscope/Accelerometer
- HC-SR04 Ultrasonic Distance Sensor
- TB6612FNG Motor Driver
- 2x DC Motors with Encoders
- 7.4V Battery (2S LiPo recommended)

### Pin Configuration
- **Motors**: TB6612 (AIN1=7, BIN1=12, PWMA=5, PWMB=6, STBY=8)
- **Encoders**: Left=Pin 2, Right=Pin 4
- **MPU6050**: I2C (SDA/SCL)
- **Ultrasonic**: TRIG=11, ECHO=A3
- **Bluetooth**: Serial (TX/RX at 115200 baud)

## Software Requirements

- Arduino IDE 1.8.x or 2.x
- Required Libraries:
  - MPU6050 (I2Cdev)
  - MsTimer2
  - Wire (built-in)

## Installation

### 1. Clone Repository
```bash
git clone https://github.com/XnoTGitHub/elegoo-tumbler-openbot.git
cd elegoo-tumbler-openbot
```

### 2. Install Arduino Libraries
Copy the following libraries to your Arduino libraries folder:
- `MPU6050`
- `I2Cdev`
- `MsTimer2`

### 3. Upload to Arduino
1. Open `Balanced_Car/Balanced_Car.ino` in Arduino IDE
2. Select **Board**: Arduino Nano Every
3. Select correct **COM Port**
4. Click **Upload**

### 4. Connect Smartphone
1. Install [OpenBot App](https://www.openbot.org/) on Android/iOS
2. Pair with Bluetooth module (HC-05/HC-06)
3. Connect in app - robot will start sending sensor data automatically

## Usage

### Control Commands

| Command | Description | Example |
|---------|-------------|---------|
| `c<L>,<R>` | Differential drive control (-255 to +255) | `c100,100` = forward |
| `f<speed>` | Forward at speed (0-255) | `f150` |
| `b<speed>` | Backward at speed (0-255) | `b100` |
| `l<speed>` | Turn left at speed (0-255) | `l80` |
| `r<speed>` | Turn right at speed (0-255) | `r80` |
| `s` | Stop | `s` |

### Sensor Data Requests

| Command | Response | Description |
|---------|----------|-------------|
| `v` or `v<ms>` | `v7.4` | Voltage (optional: set interval) |
| `w` or `w<ms>` | `w123,456` | Wheel odometry (optional: set interval) |
| `m` | `m-2.3,0.5,1.2` | IMU (angle, gyro_x, gyro_z) |
| `sonar<ms>` | - | Set sonar update interval |

### PID Tuning

| Command | Description | Example |
|---------|-------------|---------|
| `kp_bal=<N>` | Set balance P gain | `kp_bal=55` |
| `kd_bal=<N>` | Set balance D gain | `kd_bal=0.75` |
| `kp_spd=<N>` | Set speed P gain | `kp_spd=10` |
| `ki_spd=<N>` | Set speed I gain | `ki_spd=0.26` |
| `kp_turn=<N>` | Set turn P gain | `kp_turn=2.5` |
| `kd_turn=<N>` | Set turn D gain | `kd_turn=0.5` |

### Automatic Data Streaming

The robot automatically sends sensor data:
- **Voltage**: Every 1000ms (configurable)
- **Wheel Odometry**: Every 1000ms (configurable)
- **Sonar Distance**: Every 1000ms (configurable)

## Architecture

### Control Loop (5ms Timer Interrupt)
```
Timer ISR (200 Hz)
├─ Read Encoders
├─ Set MPU6050 Read Flag ← I2C happens in main loop!
├─ Balance PID (using last sensor reading)
├─ Speed PID (every 40ms)
├─ Steering PID (every 40ms)
└─ Motor Control
```

### Main Loop (Non-blocking)
```
Main Loop
├─ Read MPU6050 (when flag set) ← HIGHEST PRIORITY
├─ Update Ultrasonic (state machine)
├─ Send Voltage Data (if interval elapsed)
├─ Send Wheel Data (if interval elapsed)
└─ Process Serial Commands
```

### Key Design Decisions

**Why FLAG-based MPU6050 reading?**
- Arduino Nano Every has interrupt conflicts with I2C
- Reading I2C directly in timer ISR causes crashes
- Solution: ISR sets flag → main loop reads I2C → safe & stable

**Why state-machine ultrasonic?**
- No blocking `pulseIn()` that would delay balance control
- No additional interrupts (conflicts on Nano Every)
- Polling-based approach is fast enough for 1Hz updates

## Troubleshooting

### Robot doesn't balance
- Check MPU6050 orientation (X-axis should be along forward direction)
- Verify encoder wiring (interrupts on pins 2 & 4)
- Try PID tuning (start with defaults: kp_bal=55, kd_bal=0.75)

### No Bluetooth connection
- Check baud rate: 115200
- Verify Bluetooth module wiring (TX→RX, RX→TX)
- Try pairing with phone first (PIN usually 1234 or 0000)

### Ultrasonic sensor not working
- Verify pins: TRIG=11, ECHO=A3
- Check wiring (VCC=5V, GND=GND)
- Test with Serial Monitor - should see `s<distance>` messages

## Credits

- **Original ELEGOO Tumbller**: ELEGOO Inc.
- **OpenBot Protocol**: [OpenBot Project](https://www.openbot.org/)
- **Integration**: XnoTGitHub

## License

This project is provided as-is for educational purposes.

- ELEGOO Tumbller hardware/firmware: © ELEGOO Inc.
- OpenBot protocol: Apache 2.0 License
- Integration code: MIT License (see LICENSE file)

## Contributing

Issues and pull requests are welcome! Feel free to:
- Report bugs
- Suggest improvements
- Share your PID tuning parameters
- Add support for other Arduino boards

## Links

- [OpenBot Official Website](https://www.openbot.org/)
- [ELEGOO Tumbller Product Page](https://www.elegoo.com/)
- [Project Demo Video](https://youtu.be/mthSokrsa4k)

---

**Made with ❤️ for the maker community**
