#pragma once
// Motor rules that are pure logic, kept apart from the pins so the native unit
// tests (test/test_core) can exercise them without a board.

// The 0-255 PWM duty range (8-bit LEDC, PWM_RESOLUTION in src/common.h). Every
// motor driver passes its speed through this, so every caller gets one rule.
inline int clamp_duty(int speed) {
  return speed < 0 ? 0 : (speed > 255 ? 255 : speed);
}

// Remembers what an enable line was last driven to, because digitalRead() of an
// ESP32 OUTPUT pin does not reliably read the level back. toggle() returns the
// new state: the caller drives the pin to match.
struct EnableLatch {
  bool enabled = false;
  void set(bool on) { enabled = on; }
  bool toggle() { enabled = !enabled; return enabled; }
};
