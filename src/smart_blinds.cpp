/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#include <smart_blinds.h>

SMS_STS sms_sts;

Smart_Blinds::Smart_Blinds() {
}




void Smart_Blinds::Setup()
{
  // Setup buttons
  pinMode(PIN_BUTTON[0], INPUT_PULLUP);
  pinMode(PIN_BUTTON[1], INPUT_PULLUP);

  // Setup servo
  Serial1.begin(1000000, SERIAL_8N1, PIN_RX, PIN_TX);
  sms_sts.pSerial = &Serial1;
  sms_sts.WheelMode(ID);

  // Setup hall-effect sensors
  analogReadResolution(12);
  pinMode(PIN_HALL[0], INPUT);
  pinMode(PIN_HALL[1], INPUT);
  hall_idle[0] = analogRead(PIN_HALL[0]);
  hall_idle[1] = analogRead(PIN_HALL[1]);
  
  // Other
  Serial.begin(115200);
  delay(1000);

  // Homing sequence
  int homing_start = millis();
  sms_sts.WriteSpe(ID, MAX_RPM*0.2);
  while (true) {
    for (int i=0; i<2; i++) {
    int signal = analogRead(PIN_HALL[i])-hall_idle[i];
    
      if (signal > SENSOR_TRIGGER || signal < -SENSOR_TRIGGER) {
        Direction = STOP;

        home_pos = sms_sts.ReadPos(ID);
        last_pos = home_pos;
        full_rotations = 0;
        pos_summed = 0;
        
        Serial.println("===============[ Homing successfull! ]===============");
        return;
      }
    }

    if (millis()-homing_start >= 60000) {
      Direction = STOP;
      Serial.println("===============[ HOMING UNSUCCESSFUL ]===============");
      return;
    }
    delay(10);
  }

}




void Smart_Blinds::Update()
{
  handle_buttons();
  handle_sensors();

  update_total_pos();

  update_motor();

  Serial.println(pos_summed);

  delay(10);
}




void Smart_Blinds::handle_buttons()
{
  // Read pins and set button states
  for (int i=0; i<2; i++) {
    bool pressed = !digitalRead(PIN_BUTTON[i]);

    if (pressed) {                                                // OFF -> PRESS
      if (Button[i].state == OFF) {
        Button[i].state = PRESS;
        Button[i].pressed_ms = millis();
        Serial.println("PRESS");
      }

      else if (Button[i].state == PRESS) {                        // PRESS -> HOLD
        Button[i].state = HOLD;
      }
    }

    else {                                                        // HOLD -> RELEASE
      if (Button[i].state == PRESS || Button[i].state == HOLD) {
        Button[i].state = RELEASE;
        Serial.println("RELEASE");
      }

      else {                                                      // RELEASE -> OFF
      Button[i].state = OFF;
      Button[i].pressed_ms = 0;
      }
    }
  }

  // Stop TOP/BOTTOM command if clicking either button again
  if ((Direction == TOP || Direction == BOTTOM) &&
  (Button[0].state == PRESS || Button[1].state == PRESS)) {
    Direction = STOP;
    return;
  }

  // If holding only UP -> move UP
  if (Button[0].state == PRESS && Button[1].state != HOLD) {
    Direction = UP;
  }

  // If holding only DOWN -> move DOWN
  else if (Button[0].state != HOLD && Button[1].state == PRESS) {
    Direction = DOWN;
  }

  // Release UP = Click?
  if (Direction == UP && Button[0].state == RELEASE) {
    if (millis() - Button[0].pressed_ms <= CLICK_REG_MS) {
    Direction = TOP;
    }
    else {
      Direction = STOP;
    }
  }

  // Release DOWN = Click?
  else if (Direction == DOWN && Button[1].state == RELEASE) {
    if (millis() - Button[1].pressed_ms <= CLICK_REG_MS) {
      Direction = BOTTOM;
    }
    else {
      Direction = STOP;
    }
  }

}




void Smart_Blinds::handle_sensors()
{
  // If either sensor detects the magnet, STOP
  for (int i=0; i<2; i++) {
    int signal = analogRead(PIN_HALL[i])-hall_idle[i];
    
    if (signal > SENSOR_TRIGGER || signal < -SENSOR_TRIGGER) {
      sensors_triggered = true;
      Direction == STOP;
      // Calibrate origin
      home_pos = sms_sts.ReadPos(ID);
      last_pos = home_pos;
      full_rotations = 0;
      pos_summed = 0;
      Serial.println("HALL TRIGGER");
      return;
    }
    else {
      sensors_triggered = false;
    }
  }

}




void Smart_Blinds::update_total_pos()
{
  int pos_reading = sms_sts.ReadPos(ID);
  
  // Passing ... 4095 -> 0
  if (last_pos > 3000 && pos_reading < 1000) {
    full_rotations++;
  }

  // Passing 4095 <- 0 ...
  else if (last_pos < 1000 && pos_reading > 3000) {
    full_rotations--;
  }

  last_pos = pos_reading;

  // Calculate position adjusted for origin offset
  pos_summed = 4096 * full_rotations + last_pos - home_pos;
}




void Smart_Blinds::update_motor()
{
  if (Direction == STOP) {
    sms_sts.WriteSpe(ID, 0, 150);
    return;
  }

  // If going UP
  if (Direction == UP || Direction == TOP) {
    // At sensors (TOP)
    if (sensors_triggered) {
      sms_sts.WriteSpe(ID, 0);
      Direction = STOP;
    }
    // Slowing down close to TOP
    else if (pos_summed >= -SLOW_DOWN_MARGIN) {
      sms_sts.WriteSpe(ID, MAX_RPM*0.2);
    }
    else {
      sms_sts.WriteSpe(ID, MAX_RPM);
    }
  }

  // If going DOWN
  if (Direction == DOWN || Direction == BOTTOM) {
    // At BOTTOM limit
    if (pos_summed <= POS_BOTTOM) {
      sms_sts.WriteSpe(ID, 0);
      Direction = STOP;
    }
    // Slowing down close to BOTTOM
    else if (pos_summed <= POS_BOTTOM + SLOW_DOWN_MARGIN) {
      sms_sts.WriteSpe(ID, -MAX_RPM*0.2);
    }
    else {
      sms_sts.WriteSpe(ID, -MAX_RPM);
    }
  }

}