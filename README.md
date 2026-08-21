# ESP32_-RC_CAR
ESP32-based RC car controlled over WiFi from any mobile browser — no app required.
# ESP32 RC Car

Control an RC car from your phone's browser — no app needed. The ESP32
creates its own WiFi network and serves a control page with direction
buttons and a speed slider.

## Hardware
- ESP32 dev board
- L298N (or similar) dual motor driver
- 2 DC motors + chassis + wheels
- Separate battery pack for the motors

## Wiring
| L298N Pin | ESP32 GPIO |
|-----------|-----------|
| ENA | 14 |
| IN1 | 27 |
| IN2 | 26 |
| IN3 | 25 |
| IN4 | 33 |
| ENB | 32 |
| GND | GND (shared with ESP32) |

## Flashing
1. Open `ESP32_RC_Car.ino` in Arduino IDE.
2. Install the "ESP32" board package.
3. Select board: ESP32 Dev Module.
4. Upload.

## Driving
1. Power on the car.
2. Join WiFi network `ESP32-RC-Car` (password `rccar123`).
3. Open browser to `http://192.168.4.1`.
4. Use arrows to drive, slider for speed, square to stop.
