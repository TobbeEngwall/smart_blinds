/*
zigbee_functions
Copyright (C) 2026 Tobias Engwall
Licensed under the GNU GPL v3 or later.
*/

#pragma once

// Keep one pending command, just like the latest level in 12v_light_zigbee.
const int ZB_NONE = -2;
const int ZB_STOP = -1;

void zigbee_setup();
int zigbee_readState();              // Consume one command: STOP or 0-100% open
void zigbee_setState(int percent);   // Report the actual position back to ZHA
bool zigbee_connected();
bool zigbee_identifying();
void zigbee_pair();
