/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#include <HomeNode.h>
#include <wifi_functions.h>
#include <zigbee_functions.h>
#include <blind_controls.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

static HomeNode node(BLINDS_HOSTNAME, "Smart Blinds");

// Keep labels, ranges and NVS keys together.
struct Field {
  const char* key;
  const char* label;
  int min_value;
  int max_value;
  int* value;
};

static BlindSettings settings;
static Field fields[] = {
  {"height", "Window travel (cm)", 10, 400, &settings.height_cm},
  {"speed", "Max speed (%)", 5, 100, &settings.speed_pct},
  {"slow", "Slow / homing speed (%)", 5, 40, &settings.slow_pct},
  {"margin", "Slowdown distance (steps)", 100, 30000, &settings.slow_margin},
  {"scale", "Encoder steps per 10 cm", 100, 30000, &settings.steps_per_10cm},
  {"homeTime", "Homing timeout (s)", 2, 300, &settings.home_timeout_s},
  {"idle0", "Hall 0 idle (ADC)", 100, 3995, &settings.hall_idle[0]},
  {"idle1", "Hall 1 idle (ADC)", 100, 3995, &settings.hall_idle[1]},
  {"trigger", "Hall trigger (ADC difference)", 20, 1500, &settings.hall_trigger}
};

// Only accept whole numbers in the range displayed on the page.
static bool validNumber(const String& text, int low, int high)
{
  if (text.isEmpty() || text.length() > 6) return false;
  for (size_t i = 0; i < text.length(); i++) {
    if (text[i] < '0' || text[i] > '9') return false;
  }
  return text.toInt() >= low && text.toInt() <= high;
}

static void load_settings(Smart_Blinds& blinds)
{
  for (Field& field : fields) {
    int value = node.settings().getUInt(field.key, *field.value);
    if (value >= field.min_value && value <= field.max_value) *field.value = value;
  }
  blinds.Configure(settings);
}

void wifi_setup(Smart_Blinds& blinds)
{
  WebPortal& web = node.web();
  web.addControls(BLIND_CONTROLS, [&blinds](WebServer& server) {
    String command = server.arg("command");
    if (command == "stop") {
      blinds.Stop();
      server.send(200, "text/plain", "Stop requested");
      return;
    }
    if (command == "pair" && blinds.Idle()) {
      server.send(200, "text/plain", "Resetting Zigbee pairing");
      zigbee_pair();
      return;
    }
    if (command == "home" && blinds.Home()) {
      server.send(200, "text/plain", "Checking upper magnet");
      return;
    }
    if (validNumber(command, 0, 100) && blinds.SetPosition(command.toInt())) {
      server.send(200, "text/plain", "Target " + command + "% open");
      return;
    }
    server.send(409, "text/plain", "Command rejected. Check status and home if needed.");
  });

  // First two status values also drive the position card.
  web.addStatus("Position", [&blinds]() -> String {
    int pos = blinds.Position();
    if (pos < 0) return "Unknown";
    return String(pos) + "% open";
  });
  web.addStatus("Motor", [&blinds]() -> String { return blinds.Status(); });
  web.addStatus("Zigbee", []() -> String {
    if (zigbee_identifying()) return "Identifying";
    return zigbee_connected() ? "Connected" : "Disconnected";
  });
  web.addStatus("Hall 0 / 1", [&blinds]() -> String {
    return String(blinds.Hall(0)) + " / " + String(blinds.Hall(1));
  });

  // Reuse HomeNode's settings form and persistent NVS storage.
  for (const Field& field : fields) {
    web.addNumberSetting(field.key, field.label, *field.value, field.min_value, field.max_value);
  }
  web.beforeSave([&blinds](WebServer& server) {
    BlindSettings previous = settings;
    for (Field& field : fields) {
      String value = server.arg(field.key);
      if (!validNumber(value, field.min_value, field.max_value)) {
        settings = previous;
        return false;
      }
      *field.value = value.toInt();
    }
    if (blinds.Configure(settings)) return true;
    settings = previous;
    return false;
  });

  // Both browser and PlatformIO OTA use the same motor interlock.
  web.onMaintenance([&blinds](bool active) { blinds.Maintenance(active); });
  node.begin(BLINDS_WIFI_SSID, BLINDS_WIFI_PASSWORD, BLINDS_OTA_PASSWORD);
  load_settings(blinds);
}

void wifi_update()
{
  node.update();
}
