/*
 * smart_blinds
 * Copyright (C) 2026 Tobias Engwall
 * Licensed under the GNU GPL v3 or later.
 */

#include <smart_blinds.h>

Smart_Blinds smart_blinds;



void setup()
{
  smart_blinds.Setup();
}

void loop()
{
  smart_blinds.Update();
}