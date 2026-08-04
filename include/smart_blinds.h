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
const uint PIN_HALL[2] = {0, 1};
const uint PIN_BUTTON[2] = {2, 21};  // 2 = UP, 21 = DOWN

// Servo
const uint ID = 1;
const int MAX_RPM = 4095;  // Max is 4095
const int CM_TO_POS_SCALING = -530.3;
const int POS_BOTTOM = CM_TO_POS_SCALING * 132; // cm between TOP and BOTTOM of blinds
const int SLOW_DOWN_MARGIN = 4000;
enum DriveDirection { UP, DOWN, TOP, BOTTOM, STOP };

// Buttons
const int CLICK_REG_MS = 500;
enum ButtonState { OFF, PRESS, HOLD, RELEASE };
struct ButtonInfo {
  ButtonState state;
  uint pressed_ms;
};

// Sensors
const int HALL_MAX = 2400; // Magnet directly against sensor
const int SENSOR_TRIGGER = 0.15*(HALL_MAX-1650); // ~15% = +110/-110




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
    int home_pos = 0;

    // Buttons
    ButtonInfo Button[2] = {};

    // Sensors
    int hall_idle[2];   // Noisy around +50/-50
    bool sensors_triggered;



    // Methods
    void handle_buttons();
    void handle_sensors();

    void update_total_pos();
    
    void update_motor();

};
