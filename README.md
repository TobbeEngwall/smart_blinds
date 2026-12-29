# Smart Blinds

Cord-operated window blinds with a Seeed Studio XIAO ESP32-C6, a Waveshare ST3215-HS and two analog Hall sensors. Control the lift from physical buttons, Home Assistant over Zigbee or the HomeNode web page.

**0% means closed at the bottom. 100% means open at the top.** A slider command moves to the specified percentage of the calibrated travel. The reported position is an estimate based on encoder steps. Cord stretch, spool diameter and braking distance affect accuracy.

## First start

**The motor homes upwards after every restart, including after a firmware update.** Test with the cord disconnected first. Keep power within reach. The software cannot limit cord tension or guarantee a stop if the servo bus is disconnected.

1. Open this folder in VS Code with PlatformIO. Use a short path such as `C:\pio\smart_blinds` on Windows. The project pins pioarduino 61.04.00, Arduino-ESP32 4.0.0 and SCServo 1.0.1.
2. Copy `include/secrets.example.h` to `include/secrets.h`. Fill in your 2.4 GHz Wi-Fi SSID, Wi-Fi password and a unique OTA password of at least 12 characters. The local file is ignored by Git. Without an SSID or a long enough OTA password, Wi-Fi stays off and the buttons and Zigbee remain available.
3. Check the pins and defaults in `include/smart_blinds.h`. The two SS49E sensors watch **the same top magnet**. Both must be connected. The bottom is a software limit.
4. Flash over USB using the default PlatformIO environment. This installs the new partition table with two firmware slots. The driver needs power for homing. Allow five seconds for startup.
5. Check that the free spool turns in the UP direction. Bring the magnet to each sensor in turn on separate homing runs. Either should stop the motor. Press either button to abort homing. Use the web page to retry, or restart.
6. Open [smart-blinds.local](http://smart-blinds.local/) or use the IP printed at 115200 baud. Log in as **admin** with the OTA password. Check the sensor readings, save settings and confirm the direction before attaching the cord. Start with a short travel and low speed.

The portal uses HTTP with Basic authentication. Keep it on your trusted LAN. Do not expose it to the internet or share compiled firmware containing your credentials.

## Wiring used here

| Connection | XIAO GPIO |
| --- | --- |
| Servo driver RX from XIAO TX | 16 |
| Servo driver TX to XIAO RX | 17 |
| UP / DOWN buttons to GND, internal pull-ups | 2 / 21 |
| Hall 0 / Hall 1 analog outputs | 0 / 1 |

The existing Waveshare bus driver handles the single-wire servo bus. Servo ID 1, 1 Mbps, 8N1. The firmware expects positive speed to raise the blind and a 0–4095 encoder reading per turn in wheel mode.

## Home Assistant OS with ZHA

1. Enable joining in Zigbee Home Automation using **Add device**, then start the controller. Look for **TE Smart Blinds**. The device uses endpoint 10 as a lift-only Window Covering.
2. If previously paired, stop the motor and select **Maintenance → Reset Zigbee pairing** on the portal. This restarts the controller and runs homing again.
3. Add a manual dashboard card using [examples/home_assistant.yaml](examples/home_assistant.yaml). Replace `cover.smart_blinds` with the actual entity ID assigned by ZHA. The [Home Assistant card features](https://www.home-assistant.io/dashboards/features/) provide a position slider and open, stop and close buttons.

The Zigbee adapter converts percent closed to percent open. The motor loop sends its measured position back through the same endpoint. During a fault or homing, position requests are blocked and ZHA may show the last known value. Check the HomeNode status before retrying.

## Local controls and calibration

A short press continues automatically to the corresponding end. Hold longer than 500 ms for manual control and release to stop. Either button cancels an automatic move. DOWN can leave an active top sensor.

HomeNode saves these settings in NVS while the motor is stopped. They survive a normal restart. The current position is never persisted.

| Setting | Default | How to adjust |
| --- | ---: | --- |
| Window travel | 132 cm | Measure the distance between the fully open and closed positions. Allow room for braking. |
| Max speed | 100% | Lower for less noise. Applies in both directions. |
| Slow / homing speed | 20% | Applies near all targets and during homing, capped at max speed. |
| Slowdown distance | 4000 steps | Increase for an earlier slowdown. About 7.5 cm at the default scale. |
| Encoder steps per 10 cm | 5303 | Adjust for the actual cord spool. |
| Homing timeout | 105 s | Increase if lowering the speed makes a complete home take longer. Normal moves have a 300 s limit. |
| Hall 0 / Hall 1 idle | 1600 each | With the magnet away, copy the typical raw readings from Status. |
| Hall trigger | 112 | Absolute deviation from idle, either polarity. Keep above idle noise and below the weakest magnet signal. |

For a scale check, home at the top, request a known drop and measure how far the blind actually moves. For example, with 100 cm travel and a 50% target, the requested drop is 50 cm. Use `new scale = old scale × requested drop / measured drop`. Home again before reducing travel. Test several positions because winding layers can change the effective spool diameter.

After a communication failure, interrupted home, missing movement or timeout, correct the cause and select **Maintenance → Home to upper magnet**. A stop request is retried if the servo does not acknowledge it. The stall check detects a lack of encoder movement for 750 ms. It cannot detect all obstructions.

## Building and updating

Run from the project root using the PlatformIO terminal.

```powershell
# First installation or a partition table change
pio run -e seeed_xiao_esp32c6 -t upload

# Build a firmware file for the HomeNode update page
pio run -e seeed_xiao_esp32c6
```

For browser updates, stop the blind and select **Update firmware**. Choose `.pio/build/seeed_xiao_esp32c6/firmware.bin`. The combined `firmware.factory.bin` includes the bootloader and partition table and is unsuitable for the web uploader. Motion is blocked during updates. Keep the same credentials in the new build.

For PlatformIO OTA, set the current device password in the terminal session. Override the host with `--upload-port 192.168.x.y` if mDNS is unavailable or you changed the hostname.

```powershell
$env:BLINDS_OTA_PASSWORD = [System.Net.NetworkCredential]::new('', (Read-Host 'OTA password' -AsSecureString)).Password
pio run -e ota -t upload
Remove-Item Env:BLINDS_OTA_PASSWORD
```

## Code map

- `src/main.cpp` loads settings, starts the controller and runs the network task separately so HTTP waits do not delay the motor loop.
- `src/smart_blinds.cpp` keeps the original Setup / Update flow. Each update handles buttons, checks the magnet, accumulates encoder deltas and updates the motor. The same target logic handles both sliders.
- `src/zigbee_functions.cpp` and its header adapt the callback and latest-command pattern from [12v_light_zigbee](https://github.com/TobbeEngwall/12v_light_zigbee/tree/9aa75c6392dc5c8516e45447c9649e6f8ab1616c) to a Zigbee end device with a Window Covering endpoint.
- `src/wifi_functions.cpp` registers controls, status and settings. The slider HTML and JavaScript live in `include/blind_controls.h`.
- `lib/HomeNode` comes from [soundbar_parasite](https://github.com/TobbeEngwall/soundbar_parasite/tree/5f99cda28ba5533a61caadd27f9c3355aead5d28/lib/HomeNode). Changes add optional controls, settings validation, authenticated routes, a live status event and OTA motor interlocks.

## Tests

Run the motor tests on a computer with a C++17 compiler. The test substitutes GPIO, the clock and servo feedback while compiling the real controller. The optional JavaScript test uses Node.js and jsdom.

```sh
g++ -std=c++17 -Wall -Wextra -Itest/host -Iinclude src/smart_blinds.cpp test/host/test_blinds.cpp -o test_blinds
./test_blinds
npm install --no-save --no-package-lock jsdom@26
node test/host/test_web.cjs
```

These tests do not exercise physical braking, radio pairing, the real sensors or an actual firmware upload.

## License

GNU GPL v3 or later. See [LICENSE](LICENSE).
