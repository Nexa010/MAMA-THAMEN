# Mama Thamen — Vehicle Safety System

> An Arduino-based embedded safety system for electric rickshaws in Bangladesh

![Arduino](https://img.shields.io/badge/Platform-Arduino%20Uno-blue)
![Course](https://img.shields.io/badge/Course-CSE360%20Computer%20Interfacing-green)
![University](https://img.shields.io/badge/University-BRAC%20University-red)

---

## Overview

Electric rickshaws are one of the most common modes of transport in Bangladesh, but overspeeding and reckless driving have led to frequent road accidents causing serious injuries, fatalities, and traffic disruption.

**Mama Thamen** (মামা থামেন — meaning "Uncle, please stop") is a STM32/Arduino-based embedded vehicle safety system that autonomously enforces safe driving conditions without relying on rider cooperation. The system monitors simulated vehicle speed via a rotary encoder and triggers a series of safety responses automatically when thresholds are crossed.

---

## Features

### 1. Overspeed Detection + 3-Stage Automatic Braking
- Speed is simulated using a rotary encoder (0–60 km/h)
- **40–49 km/h** — Warning zone: green LED blinks, buzzer ticks intermittently, LCD shows WARNING
- **50 km/h** — System takes full control:
  - Stage 1: Speed automatically decreases to 0 (PWM ramp down simulation)
  - Stage 2: Relay clicks — motor circuit disconnected
  - Stage 3: Steering locks at center position
- System hard locks — encoder input ignored completely

### 2. Admin Password Unlock
- After overspeed lock, LCD prompts password entry
- Rotary encoder scrolls digits (0–9), knob press confirms each digit
- Password: **0101** (4 digits)
- Correct password → relay resets, steering oscillates left-right to confirm freedom, normal operation resumes
- Wrong password → LCD shows error, retry from digit 1

### 3. Female Passenger SOS Emergency
- Dedicated panic button accessible to passenger
- Must hold for **500ms** to prevent accidental trigger
- Stage 1: Speed decreases gradually to 0
- Stage 2: Steering locks to center, relay clicks, loud tick-tock buzzer + green LED blinks for 20 seconds
- After 20 seconds → password entry required to unlock

### 4. Overload Detection
- 3 IR sensors simulate 3 passenger seats
- If all 3 seats occupied → relay clicks once as warning
- Speed automatically capped at **30 km/h** — cannot exceed regardless of encoder input
- LCD shows OVERLOAD with current speed
- When passengers clear → normal 60 km/h limit restored

### 5. Visual Speed Indicators
- **Green LED solid** → Speed 0–39 km/h (SAFE)
- **Green LED blinking** → Speed 40–49 km/h (WARNING)
- **Green LED off** → Speed 50+ km/h (DANGER / braking)

---

## Components

| Component | Specification | Quantity |
|---|---|---|
| Arduino Uno | ATmega328P, 16MHz | 1 |
| Rotary Encoder (KY-040) | CLK, DT, SW pins | 1 |
| 16x2 LCD + PCF8574 I2C | HD44780, address 0x27 | 1 |
| 5V Relay Module | 5V coil, 10A contacts | 1 |
| SG90 Servo Motor | 4.8–6V, 180° | 1 |
| Passive Buzzer | 5V | 1 |
| Green LED | 5V, 20mA | 1 |
| IR Sensor Module (FC-51) | 5-channel, 3.3–5V | 1 |
| Tactile Push Button | 6x6mm | 2 |
| Resistors 1kΩ | 1/4W | 3 |
| Breadboard | 830 tie points | 2 |
| Jumper Wires | M-M and M-F | as needed |

---

## Pin Connections

| Arduino Pin | Connected To |
|---|---|
| Pin 2 (INT0) | Encoder CLK |
| Pin 3 | Encoder DT |
| Pin 4 | Encoder SW (knob button) |
| Pin 5 | SOS panic button |
| Pin 6 (PWM) | SG90 servo signal |
| Pin 7 | Relay IN |
| Pin 8 | Passive buzzer |
| Pin 9 (PWM) | Green LED (via 1kΩ) |
| A0 | IR sensor seat 1 |
| A1 | IR sensor seat 2 |
| A2 | IR sensor seat 3 |
| A4 | LCD SDA (I2C) |
| A5 | LCD SCL (I2C) |
| 5V | Relay VCC, LCD VCC, IR VCC, buzzer, LED |
| GND | All component grounds |

---

## Communication Protocols

| Protocol | Used For | Pins |
|---|---|---|
| GPIO | Relay, buzzer, LED, buttons, IR sensors | 2,3,4,5,7,8,9,A0,A1,A2 |
| PWM | Servo angle control, LED brightness | 6, 9 |
| I2C | LCD display via PCF8574 | A4 (SDA), A5 (SCL) |
| ADC | IR sensor analog reads | A0, A1, A2 |
| Timer Interrupt | Encoder CLK instant response | Pin 2 (INT0 FALLING) |
| UART | Serial debug at 9600 baud | USB via Arduino |

---

## Speed Conditions Logic

```
Speed 0–39 km/h   →  SAFE   | Green LED solid | Buzzer off
Speed 40–49 km/h  →  WARNING | Green LED blinks | Buzzer ticks
Speed ≥ 50 km/h   →  DANGER  | Braking → Relay cut → Steering lock
3 passengers      →  OVERLOAD | Speed capped at 30 km/h
SOS pressed       →  EMERGENCY | Speed → 0 → Alert 20s → Lock
Password 0101     →  UNLOCK  | Steering free → Normal operation
```

---

## Libraries Required

Install these via Arduino IDE → Sketch → Include Library → Manage Libraries:

- **LiquidCrystal I2C** by Marco Schwartz
- **Servo** (built-in with Arduino IDE)
- **Wire** (built-in with Arduino IDE)

---

## How to Run

1. Clone this repository
2. Open `mama_thamen.ino` in Arduino IDE
3. Install required libraries listed above
4. Connect all components as per pin connection table
5. Select **Arduino Uno** as board and correct COM port
6. Upload the code
7. Open Serial Monitor at **9600 baud** for debug output

---

## Demo Flow

1. Power on → LCD shows "Mama Thamen / Starting..."
2. Rotate encoder right → speed increases on LCD, green LED on
3. Reach 40 km/h → LED blinks, buzzer ticks
4. Reach 50 km/h → braking starts, speed decreases automatically
5. Speed hits 0 → relay clicks, steering locks to center
6. LCD shows password prompt → enter 0101 using encoder
7. Correct password → relay resets, steering swings left-right, system unlocks
8. Block all 3 IR sensors → relay warning click, speed capped at 30
9. Hold SOS button 500ms → emergency sequence begins

---

## Project Context

This project was developed for **CSE360 — Computer Interfacing** at BRAC University as a demonstration of how low-cost embedded systems can address real road safety challenges in Bangladesh. The entire system runs on a desktop demo board — no physical rickshaw required.

---

## Team

**Student ID:** 22301142
**Course:** CSE360 — Computer Interfacing
**Institution:** BRAC University

---

## License

This project is open source and free to use for educational purposes.
