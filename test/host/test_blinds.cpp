// Exercise the real motor loop with simulated buttons, sensors and encoder.
#include <smart_blinds.h>
#include <cassert>
#include <cstring>
#include <iostream>

Smart_Blinds blinds;
BlindSettings config;

void tick(int steps = 0, int elapsed = 10)
{
  delay(elapsed);
  encoder = (encoder + STEPS_PER_TURN + steps) % STEPS_PER_TURN;
  blinds.Update();
}

void button(int index, bool down)
{
  pins[PIN_BUTTON[index]] = !down;
  for (int i = 0; i < 4; i++) tick();
}

int main()
{
  // Simplify the scale to 10,000 steps for full travel.
  config.height_cm = 100;
  config.steps_per_10cm = 1000;
  config.slow_margin = 1000;
  config.speed_pct = 60;
  assert(blinds.Configure(config));
  pins[0] = 1600;
  pins[1] = 1900;
  encoder = 200;
  blinds.Setup();
  assert(blinds.Idle() && blinds.Position() == 100 && speed_command == 0);

  // Leave the active top sensor, passing encoder zero in both directions.
  assert(!blinds.SetPosition(-1) && !blinds.SetPosition(101));
  assert(blinds.SetPosition(50));
  tick();
  assert(speed_command == -MAX_SPEED * 60 / 100);
  assert(!blinds.Configure(config));
  pins[1] = 1600;
  for (int i = 0; i < 40; i++) tick(-100);
  assert(speed_command == -MAX_SPEED * 20 / 100);
  for (int i = 0; i < 10; i++) tick(-100);
  assert(blinds.Idle() && blinds.Position() == 50 && !speed_command);
  assert(blinds.SetPosition(75));
  for (int i = 0; i < 25; i++) tick(100);
  assert(blinds.Idle() && blinds.Position() == 75 && !speed_command);
  assert(blinds.SetPosition(0));
  for (int i = 0; i < 75; i++) tick(-100);
  assert(blinds.Idle() && blinds.Position() == 0 && !speed_command);

  // A click continues after release. Either button can interrupt it.
  button(0, true);
  button(0, false);
  assert(speed_command > 0);
  button(1, true);
  button(1, false);
  assert(!speed_command && blinds.Idle());
  button(0, true);
  for (int i = 0; i < 60; i++) tick(10);
  button(0, false);
  assert(blinds.Idle() && !speed_command && blinds.Position() == 6);

  // Top magnet with opposite polarity. A stale target must not restart.
  assert(blinds.SetPosition(100));
  pins[0] = 1300;
  tick();
  pins[0] = 1600;
  tick();
  assert(blinds.Idle() && blinds.Position() == 100 && !speed_command);

  // OTA stops and blocks all movement. A missed stop is retried.
  assert(blinds.SetPosition(5));
  tick();
  blinds.Maintenance(true);
  assert(!speed_command && !blinds.SetPosition(0) && !blinds.Home());
  button(1, true);
  button(1, false);
  blinds.Maintenance(false);
  tick();
  assert(!speed_command);
  assert(blinds.SetPosition(0));
  tick();
  acknowledge = false;
  blinds.Stop();
  assert(!blinds.Idle() && !blinds.SetPosition(20));
  acknowledge = true;
  tick();
  assert(!speed_command && blinds.Position() == -1);

  // An interrupted home, missing encoder, stall and timeout require re-homing.
  assert(blinds.Home());
  tick();
  assert(speed_command > 0 && !blinds.SetPosition(50));
  button(1, true);
  button(1, false);
  assert(!speed_command && blinds.Position() == -1);
  assert(blinds.Home());
  encoder = -1;
  blinds.Update();
  assert(!speed_command && !strcmp(blinds.Status(), "Encoder feedback lost"));
  encoder = 0;
  assert(blinds.Home());
  for (int i = 0; i < 80; i++) tick();
  assert(!speed_command && !strcmp(blinds.Status(), "No movement"));
  config.home_timeout_s = 2;
  assert(blinds.Configure(config) && blinds.Home());
  for (int i = 0; i < 20; i++) tick(10, 100);
  assert(!speed_command && !strcmp(blinds.Status(), "Homing limit reached"));
  std::cout << "Motor tests passed\n";
}
