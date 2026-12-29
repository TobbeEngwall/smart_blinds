#pragma once
#include <smart_blinds.h>

// Set up HomeNode once, then service the portal from the network task.
void wifi_setup(Smart_Blinds& blinds);
void wifi_update();
