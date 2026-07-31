/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#pragma once

#include <SCServo.h>



// Pins
const uint PIN_RX = 17;
const uint PIN_TX = 16;
const uint PIN_BUTTON[2] = {0, 1};  // 0 = UP, 1 = DOWN

// Servo
const uint ID = 1;
const int MAX_RPM = 4095;  // Max is 4095
const int POS_BOTTOM = -30000;
const int SLOW_DOWN_MARGIN = 3000;
enum DriveDirection { UP, DOWN, TOP, BOTTOM, STOP };

// Buttons
const int CLICK_REG_MS = 1000;
enum ButtonState { OFF, PRESS, HOLD, RELEASE };
struct ButtonInfo {
  ButtonState state;
  uint pressed_ms;
};

// Test stuff
enum FeedbackType {
  POSITION,
  SPEED,
  LOAD,
  VOLTAGE,
  TEMPERATURE,
  MOVING,
  CURRENT,
  MODE
};



class Smart_Blinds {

  public:
    Smart_Blinds();
    void Setup();
    void Update();

  private:
    // Servo
    DriveDirection Direction = UP;
    int full_rotations = 0;
    int last_pos = 0;
    int pos_summed = 0;

    // Buttons
    ButtonInfo Button[2] = {};
    
    // Test stuff
    FeedbackType type = SPEED;



    // Methods
    void read_buttons();
    void handle_buttons();

    void update_total_pos();
    void detect_stop();
    void calibrate_pos();
    
    void update_motor();
    void safety_timeout();
};
