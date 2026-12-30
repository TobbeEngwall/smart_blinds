/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#include <smart_blinds.h>

SMS_STS sms_sts;

void Smart_Blinds::Setup()
{
  // Let the driver and servo power up before sending the first command.
  delay(5000);
  for (int i = 0; i < 2; i++) {
    pinMode(PIN_BUTTON[i], INPUT_PULLUP);
    pinMode(PIN_HALL[i], INPUT);
  }
  analogReadResolution(12);

  // Setup servo
  Serial1.begin(1000000, SERIAL_8N1, PIN_RX, PIN_TX);
  sms_sts.pSerial = &Serial1;
  sms_sts.IOTimeOut = 15; // Limit the wait for a missing servo reply
  Home();
}

void Smart_Blinds::Update()
{
  std::lock_guard<std::mutex> guard(lock);
  // Keep trying to stop if the servo did not acknowledge the command.
  if (stop_pending) {
    stop_pending = !sms_sts.WriteSpe(ID, 0, 150);
    return;
  }
  if (maintenance) return;

  // Buttons remain available during homing, including emergency stop.
  handle_buttons();
  handle_sensors();
  if (update_total_pos()) {
    update_motor();
  }
}

bool Smart_Blinds::Configure(const BlindSettings& settings)
{
  std::lock_guard<std::mutex> guard(lock);
  if (Direction != STOP || maintenance) return false;

  // Never move the bottom limit above the stopped blind.
  int bottom = -(settings.height_cm * settings.steps_per_10cm + 5) / 10;
  if (homed && pos_summed < bottom - 30) return false;
  config = settings;
  pos_bottom = bottom;
  return true;
}

bool Smart_Blinds::Home()
{
  std::lock_guard<std::mutex> guard(lock);
  if (maintenance || stop_pending || Direction != STOP) return false;

  // Verify communication before moving. A failed home blocks position commands.
  homed = false;
  fault = nullptr;
  if (sms_sts.Ping(ID) != (int)ID) {
    stop_servo("No servo response");
    return false;
  }

  // Wheel mode is stored in the servo. Avoid rewriting it at each boot.
  if (sms_sts.ReadMode(ID) != 1) {
    sms_sts.WheelMode(ID);
    if (sms_sts.ReadMode(ID) != 1) {
      stop_servo("Wheel mode unavailable");
      return false;
    }
  }
  stop_servo();
  if (stop_pending) return false;
  last_pos = sms_sts.ReadPos(ID);
  if (last_pos < 0 || last_pos >= STEPS_PER_TURN) {
    stop_servo("Invalid start position");
    return false;
  }

  // Check the magnet before driving, including after a reboot at the top.
  pos_summed = 0;
  last_read_ms = millis();
  start_move(HOMING, 0);
  handle_sensors();
  return true;
}

void Smart_Blinds::start_move(DriveDirection direction, int target)
{
  // Repeated slider messages must not restart the stall timer.
  if (Direction == STOP) {
    started_ms = last_motion_ms = millis();
    start_pos = motion_pos = pos_summed;
  }

  Direction = direction;
  target_pos = target;
}

bool Smart_Blinds::SetPosition(int percent)
{
  std::lock_guard<std::mutex> guard(lock);
  if (!homed || maintenance || percent < 0 || percent > 100) return false;

  // Full open uses the magnet. Intermediate positions use the encoder.

  // Compensate for changing spool diameter
  float corrected = percent + 0.0018f * percent * (100 - percent);
  int target = pos_bottom * (100 - corrected) / 100;
  
  if (percent == 100) start_move(TOP, 0);
  else if (percent == 0) start_move(BOTTOM, pos_bottom);
  else if (abs(target - pos_summed) <= 15) stop_servo();
  else {
    start_move(TARGET, target);
    start_pos = pos_summed;
  }
  return true;
}

void Smart_Blinds::Stop()
{
  std::lock_guard<std::mutex> guard(lock);
  stop_servo();
}

void Smart_Blinds::stop_servo(const char* error)
{
  // Send the stop immediately, including on timeout or lost feedback.
  stop_pending = !sms_sts.WriteSpe(ID, 0, 150);
  if (stop_pending) error = "Stop not acknowledged";
  last_speed = 0;
  Direction = STOP;
  if (error) {
    homed = false;
    fault = error;
    Serial.println(error);
  }
}

void Smart_Blinds::handle_buttons()
{
  // Debounce each button and generate one PRESS and RELEASE per click.
  uint32_t now = millis();
  for (int i = 0; i < 2; i++) {
    ButtonInfo& b = Button[i];
    bool pressed = !digitalRead(PIN_BUTTON[i]);
    if (pressed != b.raw) {
      b.raw = pressed;
      b.changed_ms = now;
    }

    if (b.state == PRESS) b.state = HOLD;
    if (b.state == RELEASE) b.state = OFF;
    if (now - b.changed_ms < 25) continue;

    if (pressed && b.state == OFF) {
      b.state = PRESS;
      b.pressed_ms = now;
    }
    else if (!pressed && b.state == HOLD) {
      b.state = RELEASE;
    }
  }

  // Either button cancels an automatic move. Both together always stop.
  bool press = Button[0].state == PRESS || Button[1].state == PRESS;
  if ((press && Direction != STOP) || (Button[0].raw && Button[1].raw)) {
    stop_servo();
    return;
  }
  if (!homed) return;

  // Hold for manual motion. Release a short click to continue automatically.
  if (Button[0].state == PRESS) start_move(UP, 0);
  else if (Button[1].state == PRESS) start_move(DOWN, pos_bottom);

  if (Direction == UP && Button[0].state == RELEASE) {
    if (now - Button[0].pressed_ms <= CLICK_REG_MS) Direction = TOP;
    else stop_servo();
  }
  else if (Direction == DOWN && Button[1].state == RELEASE) {
    if (now - Button[1].pressed_ms <= CLICK_REG_MS) Direction = BOTTOM;
    else stop_servo();
  }
}

void Smart_Blinds::handle_sensors()
{
  // Both Hall sensors watch the top. Use measured idle values, even at boot.
  sensors_triggered = false;
  for (int i = 0; i < 2; i++) {
    hall_raw[i] = analogRead(PIN_HALL[i]);
    if (abs(hall_raw[i] - config.hall_idle[i]) > config.hall_trigger) {
      sensors_triggered = true;
    }
  }

  // Only stop on the way up. DOWN must be able to leave the magnet.
  if (sensors_triggered && going_up()) {
    stop_servo();
    last_pos = sms_sts.ReadPos(ID);
    if (last_pos < 0 || last_pos >= STEPS_PER_TURN) {
      stop_servo("No position at top");
      return;
    }
    last_read_ms = millis();
    pos_summed = 0;
    homed = true;
    Serial.println("HALL TRIGGER - top calibrated");
  }
}

bool Smart_Blinds::update_total_pos()
{
  if (!homed && Direction != HOMING) return false;

  // Never count a read error as a turn.
  int pos_reading = sms_sts.ReadPos(ID);
  uint32_t now = millis();
  if (pos_reading < 0 || pos_reading >= STEPS_PER_TURN || now - last_read_ms > 250) {
    stop_servo("Encoder feedback lost");
    return false;
  }

  // Correct the signed difference when passing 4095 -> 0 or 0 -> 4095.
  int delta = pos_reading - last_pos;
  if (delta < -2048) delta += STEPS_PER_TURN;
  else if (delta > 2048) delta -= STEPS_PER_TURN;
  pos_summed += delta;
  last_pos = pos_reading;
  last_read_ms = now;
  return true;
}

bool Smart_Blinds::going_up() const
{
  return Direction == HOMING || Direction == UP || Direction == TOP ||
         (Direction == TARGET && target_pos > start_pos);
}

void Smart_Blinds::update_motor()
{
  if (Direction == STOP) return;

  // Stop when the target is crossed. Do not reverse to chase overshoot.
  bool opening = going_up();
  int remaining = opening ? target_pos - pos_summed : pos_summed - target_pos;

  if (Direction == TARGET && remaining <= 0) {
    stop_servo();
    return;
  }
  if (!opening && pos_summed <= pos_bottom) {
    stop_servo();
    return;
  }

  // Guard against a missing magnet, jammed cord or a stalled encoder.
  uint32_t now = millis();
  if (abs(pos_summed - motion_pos) >= 5) {
    motion_pos = pos_summed;
    last_motion_ms = now;
  }
  if (now - last_motion_ms > 750) {
    stop_servo("No movement");
    return;
  }
  if (Direction == HOMING) {
    if (now - started_ms >= config.home_timeout_s * 1000UL ||
        pos_summed > -pos_bottom + config.steps_per_10cm / 10) {
      stop_servo("Homing limit reached");
      return;
    }
  }
  else if ((opening && pos_summed > config.steps_per_10cm / 10) ||
           now - started_ms > 300000UL) {
    stop_servo("Travel limit reached");
    return;
  }

  // Slow down near any target. The configured cruise speed is always the cap.
  int speed_pct = config.speed_pct;
  if (Direction == HOMING || remaining <= config.slow_margin) {
    speed_pct = min(speed_pct, config.slow_pct);
  }
  int speed = MAX_SPEED * speed_pct / 100;
  if (!opening) speed = -speed;

  // Avoid re-sending the same speed every 10 ms.
  if (speed != last_speed) {
    if (!sms_sts.WriteSpe(ID, speed, 150)) {
      stop_servo("Speed command failed");
      return;
    }
    last_speed = speed;
  }
}

void Smart_Blinds::Maintenance(bool active)
{
  std::lock_guard<std::mutex> guard(lock);
  // Lock out buttons and remote commands while writing firmware.
  if (active) stop_servo();
  maintenance = active;
  last_read_ms = millis();
}

int Smart_Blinds::Position()
{
  std::lock_guard<std::mutex> guard(lock);
  if (!homed || !pos_bottom) return -1;
  return constrain(100 - (pos_summed * 100 + pos_bottom / 2) / pos_bottom, 0, 100);
}

const char* Smart_Blinds::Status()
{
  std::lock_guard<std::mutex> guard(lock);
  if (maintenance) return "Updating";
  if (fault) return fault;
  if (Direction == HOMING) return "Homing";
  if (!homed) return "Home required";
  if (Direction == STOP) return "Stopped";
  return going_up() ? "Opening" : "Closing";
}

int Smart_Blinds::Hall(int i)
{
  std::lock_guard<std::mutex> guard(lock);
  return hall_raw[i];
}

bool Smart_Blinds::Idle()
{
  std::lock_guard<std::mutex> guard(lock);
  return Direction == STOP && !maintenance && !stop_pending;
}
