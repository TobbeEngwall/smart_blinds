/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#pragma once

#include <SCServo.h>
#include <mutex>

// Pins (GPIO numbers on the XIAO ESP32-C6)
const uint PIN_RX = 17;
const uint PIN_TX = 16;
const uint PIN_HALL[2] = {0, 1};    // Two sensors for the same top magnet
const uint PIN_BUTTON[2] = {2, 21}; // UP, DOWN

// Servo speed commands are in encoder steps per second.
const uint ID = 1;
const int MAX_SPEED = 4095;
const int STEPS_PER_TURN = 4096;
enum DriveDirection { UP, DOWN, TOP, BOTTOM, STOP, HOMING, TARGET };

// Buttons
const uint CLICK_REG_MS = 500;
enum ButtonState { OFF, PRESS, HOLD, RELEASE };
struct ButtonInfo {
  ButtonState state;
  uint32_t pressed_ms;
  uint32_t changed_ms;
  bool raw;
};

// Adjustable values. Only settings are saved, never the moving position.
struct BlindSettings {
  int height_cm = 132;
  int speed_pct = 100;
  int slow_pct = 20;
  int slow_margin = 4000;          // Encoder steps before the target
  int steps_per_10cm = 5303;       // Original scale: 530.3 steps/cm
  int hall_idle[2] = {1600, 1600}; // Measure with the magnet away
  int hall_trigger = 112;
  int home_timeout_s = 105;
};

class Smart_Blinds {
public:
  void Setup();
  void Update();

  // Shared controls for HomeNode and Zigbee. Percent means percent open.
  bool SetPosition(int percent);
  void Stop();
  bool Home();
  bool Configure(const BlindSettings& settings);
  void Maintenance(bool active);
  int Position();
  const char* Status();
  int Hall(int i);
  bool Idle();

private:
  // Web requests and the motor loop run on different tasks.
  std::mutex lock;
  BlindSettings config;
  ButtonInfo Button[2] = {};
  DriveDirection Direction = STOP;
  bool maintenance = false;
  bool stop_pending = false;
  bool homed = false;
  const char* fault = nullptr;

  // Servo positions are negative below the top.
  int last_pos = 0;
  int pos_summed = 0;
  int pos_bottom = 0;
  int target_pos = 0;
  int last_speed = 0;
  int hall_raw[2] = {};
  bool sensors_triggered = false;
  uint32_t started_ms = 0;
  uint32_t last_motion_ms = 0;
  uint32_t last_read_ms = 0;
  int start_pos = 0;
  int motion_pos = 0;

  // Keep the original Update() flow. These helpers run with the lock held.
  void handle_buttons();
  void handle_sensors();
  bool update_total_pos();
  void start_move(DriveDirection direction, int target);
  void stop_servo(const char* error = nullptr);
  bool going_up() const;
  void update_motor();
};
