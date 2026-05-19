#pragma once

#include <stdint.h>

namespace pins {
constexpr uint8_t STATUS_LED   = 2;
constexpr uint8_t CLEANING_LED = 4;
constexpr uint8_t START_BUTTON = 5;

constexpr uint8_t SONAR_TRIG = 6;
constexpr uint8_t SONAR_ECHO = 7;

constexpr uint8_t WHEEL_LEFT  = 15;
constexpr uint8_t WHEEL_RIGHT = 16;
constexpr uint8_t BRUSH       = 17;
}  // namespace pins

namespace cfg {
// Obstacle is "too close" below this distance (cm).
constexpr float OBSTACLE_DISTANCE_CM = 25.0f;
// Sonar readings beyond this are treated as "no echo" (cm).
constexpr float SONAR_MAX_RANGE_CM = 400.0f;

// Continuous-rotation servo speeds. 90 = stop.
constexpr int WHEEL_STOP     = 90;
constexpr int WHEEL_FORWARD  = 130;
constexpr int WHEEL_REVERSE  = 50;

// Brush sweep limits (degrees).
constexpr int BRUSH_MIN_ANGLE = 30;
constexpr int BRUSH_MAX_ANGLE = 150;
constexpr int BRUSH_STEP_DEG  = 5;

// Timing (ms).
constexpr unsigned long SENSE_INTERVAL_MS  = 100;
constexpr unsigned long BRUSH_INTERVAL_MS  = 40;
constexpr unsigned long AVOID_BACKUP_MS    = 700;
constexpr unsigned long AVOID_TURN_MS      = 600;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 50;

constexpr unsigned long SERIAL_BAUD = 115200;
}  // namespace cfg
