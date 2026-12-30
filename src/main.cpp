/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#include <smart_blinds.h>
#include <wifi_functions.h>
#include <zigbee_functions.h>
#include <WiFi.h>
#include <esp_coexist.h>

Smart_Blinds smart_blinds;

// Keep network waits and slow HTTP clients out of the motor loop.
void network_task(void*)
{
  while (WiFi.status() != WL_CONNECTED) {
    wifi_update();
    delay(100);
  }

  Serial.println("WiFi connected - starting Zigbee");
  zigbee_setup();

  uint32_t last_report = 0;
  while (true) {
    wifi_update();

    // Publish the measured position at most four times per second.
    if (millis() - last_report >= 250) {
      last_report = millis();
      zigbee_setState(smart_blinds.Position());
    }
    delay(10);
  }
}

void setup()
{
  Serial.begin(115200);
  delay(10000);
  esp_coex_wifi_i154_enable();
  wifi_setup(smart_blinds); // Load the saved window settings before homing
  smart_blinds.Setup();

  if (xTaskCreate(network_task, "HomeNode", 12288, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Network task failed. Local buttons only.");
  }
}

void loop()
{
  // Consume each Zigbee command once. The buttons can override it.
  int command = zigbee_readState();
  if (command == ZB_STOP) smart_blinds.Stop();
  else if (command >= 0) smart_blinds.SetPosition(command);

  smart_blinds.Update();
  delay(10);
}
