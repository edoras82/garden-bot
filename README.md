# garden-bot

Firmware for a small **garden-cleaning robot** built on an **ESP32-S3**.
Written in Arduino/C++ with PlatformIO, and ready to run in the
[Wokwi](https://wokwi.com) simulator — no hardware required.

## What it does

A non-blocking state machine drives the robot around, runs a sweeping
brush, and avoids obstacles:

```
IDLE ──button──▶ CLEANING ──obstacle──▶ AVOID_BACKUP ──▶ AVOID_TURN ──▶ CLEANING
  ▲                  │                       │                │
  └────── button ────┴───────── button ──────┴──── button ────┘
```

- **IDLE** — motors stopped, status LED slow-blinks, waiting for the button.
- **CLEANING** — drives forward, brush sweeps, watching the sonar.
- **AVOID_BACKUP** — reverses for a moment after detecting an obstacle.
- **AVOID_TURN** — turns away, then resumes cleaning.

The push button toggles cleaning on/off from any state.

## Hardware / simulated parts

| Component            | Role                        | ESP32-S3 GPIO |
|----------------------|-----------------------------|---------------|
| HC-SR04 ultrasonic   | Obstacle detection          | TRIG 6, ECHO 7|
| Servo (continuous)   | Left drive wheel            | 15            |
| Servo (continuous)   | Right drive wheel           | 16            |
| Servo                | Cleaning brush sweep        | 17            |
| LED (green)          | Status / heartbeat          | 2             |
| LED (blue)           | Cleaning active             | 4             |
| Push button          | Start / stop                | 5 (pull-up)   |

Pin assignments and tunable thresholds live in
[`include/Config.h`](include/Config.h).

## Project layout

```
garden-bot/
├── platformio.ini        # ESP32-S3 build config
├── wokwi.toml            # points the simulator at the built firmware
├── diagram.json          # Wokwi wiring diagram
├── include/              # module headers
│   ├── Config.h
│   ├── StatusLed.h
│   ├── ObstacleSensor.h
│   ├── DriveSystem.h
│   ├── CleaningArm.h
│   └── RobotController.h
└── src/                  # module implementations + main.cpp
```

## Build

Requires [PlatformIO](https://platformio.org/install).

```bash
pio run
```

## Simulate in Wokwi

1. Build once with `pio run` so `firmware.bin` / `firmware.elf` exist.
2. Open this folder with the
   [Wokwi for VS Code](https://docs.wokwi.com/vscode/getting-started)
   extension and start the simulation, **or** upload `diagram.json` to
   [wokwi.com](https://wokwi.com).
3. Open the serial monitor (115200 baud), press the simulated button to
   start cleaning, and drag the HC-SR04 distance slider down to trigger
   obstacle avoidance.
