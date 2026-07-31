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
	for (int i=0; i<2; i++) {
  	pinMode(PIN_BUTTON[i], INPUT_PULLUP);
  }

  // Setup servo
  Serial1.begin(1000000, SERIAL_8N1, PIN_RX, PIN_TX);
  sms_sts.pSerial = &Serial1;
  sms_sts.WheelMode(ID);

  // Other
  Serial.begin(115200);
  delay(1000);
}



void Smart_Blinds::Update()
{
	handle_buttons();

  update_total_pos();
  // detect_stop();

  // safety_timeout();
  update_motor();
	
  delay(10);
}



void Smart_Blinds::read_buttons()
{
	// Loop over the buttons
	for (int i=0; i<2; i++) {
		bool pressed = !digitalRead(PIN_BUTTON[i]);

		if (pressed) {																								// OFF -> PRESS
			if (Button[i].state == OFF) {
				Button[i].state = PRESS;
				Button[i].pressed_ms = millis();
			}

			else if (Button[i].state == PRESS) {												// PRESS -> HOLD
				Button[i].state = HOLD;
			}
		}

		else {																												// HOLD -> RELEASE
			if (Button[i].state == PRESS || Button[i].state == HOLD) {
				Button[i].state = RELEASE;
			}

			else {																											// RELEASE -> OFF
			Button[i].state = OFF;
			Button[i].pressed_ms = 0;
			}
		}

	}
}



void Smart_Blinds::handle_buttons()
{
	// Update button states
	read_buttons();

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

	pos_summed = 4095 * full_rotations + last_pos;
}



// Not working atm
void Smart_Blinds::detect_stop()
{
  static unsigned long millis_last = 0;
  static int speed_last = 0;

  if (millis() - millis_last < 100) {
    return;
  }

  millis_last = millis();

  int speed_reading = abs(sms_sts.ReadSpeed(ID));

  if (
		speed_last > 0 &&
    speed_reading < speed_last * 0.9 &&
    pos_summed < -SLOW_DOWN_MARGIN &&
    pos_summed > POS_BOTTOM + SLOW_DOWN_MARGIN &&
    Direction != STOP
  ) {
    Direction = STOP;
    Serial.println("COLLISION DETECTED!!!");
  }

  speed_last = speed_reading;
}



void Smart_Blinds::calibrate_pos()
{

}



void Smart_Blinds::update_motor()
{
  if (Direction == STOP) {
    sms_sts.WriteSpe(ID, 0);
    return;
  }

	// If going UP
	if (Direction == UP || Direction == TOP) {
		// Past limit
		if (pos_summed >= 0) {
			sms_sts.WriteSpe(ID, 0);
		}
		// Slowing down close to TOP
		else if (pos_summed >= -SLOW_DOWN_MARGIN) {
			sms_sts.WriteSpe(ID, MAX_RPM*0.2);
			Serial.print(pos_summed);
			Serial.println("SLOWING DOWN");
		}
		else {
			sms_sts.WriteSpe(ID, MAX_RPM);
			Serial.println(pos_summed);
		}
	}

	// If going DOWN
	if (Direction == DOWN || Direction == BOTTOM) {
		// Past limit
		if (pos_summed <= POS_BOTTOM) {
			sms_sts.WriteSpe(ID, 0);
		}
		// Slowing down close to BOTTOM
		else if (pos_summed <= POS_BOTTOM + SLOW_DOWN_MARGIN) {
			sms_sts.WriteSpe(ID, -MAX_RPM*0.2);
			Serial.print(pos_summed);
			Serial.println("SLOWING DOWN");
		}
		else {
			sms_sts.WriteSpe(ID, -MAX_RPM);
			Serial.println(pos_summed);
		}
	}

}



void Smart_Blinds::safety_timeout()
{

}




