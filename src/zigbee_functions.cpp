/*
zigbee_functions
Copyright (C) 2026 Tobias Engwall
Licensed under the GNU GPL v3 or later.
*/

#include <Arduino.h>
#include <zigbee_functions.h>
#include <Zigbee.h>
#include <ep/ZigbeeWindowCovering.h>
#include <atomic>

// The Zigbee callbacks run on another task. Only the motor loop uses UART.
static std::atomic<int> zigbee_position_latest{ZB_NONE};
static std::atomic<bool> zigbee_identify{false};
static std::atomic<bool> zigbee_started{false};
static std::atomic<bool> report_requested{true};

// Keep endpoint 10 from the light controller.
ZigbeeWindowCovering zbCovering(10);

// Zigbee lift is percent closed. Home Assistant and the web page use percent open.
static void setLift(uint8_t closed) {
  if (closed <= 100) {
    zigbee_position_latest = 100 - closed;
    report_requested = true;
  }
}

static void identify(uint16_t time) {
  zigbee_identify = (time > 0);
}

void zigbee_setup() {
  // Arduino-ESP32 4.x selects the role before configuring endpoints.
  if (!Zigbee.role(ZIGBEE_END_DEVICE)) {
    Serial.println("Zigbee init failed");
    return;
  }

  // This motor only lifts the blind. There is no separate tilt control.
  zbCovering.setManufacturerAndModel("TE", "Smart Blinds");
  zbCovering.setCoveringType(ROLLERSHADE);
  zbCovering.setConfigStatus(true, true, false, true, false, true, false);
  zbCovering.setLimits(0, 100, 0, 100);
  zbCovering.onOpen([]() { setLift(0); });
  zbCovering.onClose([]() { setLift(100); });
  zbCovering.onStop([]() { zigbee_position_latest = ZB_STOP; });
  zbCovering.onGoToLiftPercentage(setLift);
  zbCovering.onIdentify(identify);

  // Start without waiting for pairing. Buttons also work offline.
  Zigbee.addEndpoint(&zbCovering);
  zigbee_started = Zigbee.begin();
  Serial.println(zigbee_started ? "Zigbee started" : "Zigbee failed");
}

int zigbee_readState() {
  return zigbee_position_latest.exchange(ZB_NONE);
}

bool zigbee_connected() {
  return zigbee_started && Zigbee.connected();
}

bool zigbee_identifying() {
  return zigbee_identify;
}

void zigbee_setState(int percent) {
  // On reconnect, always publish a fresh encoder reading.
  static int last_sent = -1;
  if (!zigbee_connected() || percent < 0) {
    last_sent = -1;
    return;
  }

  int closed = 100 - percent;
  if (report_requested.exchange(false) || last_sent != closed) {
    last_sent = -1;
    if (zbCovering.setLiftPercentage(closed)) {
      last_sent = closed;
    }
  }
}

void zigbee_pair() {
  if (zigbee_started) {
    Zigbee.factoryReset();
  }
}
