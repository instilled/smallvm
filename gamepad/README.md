# esp32_gamepad — MicroBlocks + Switch controller on one ESP32

MicroBlocks firmware for an original ESP32 with PSRAM (tested build target: ESP32-WROVER-E)
that reads one Bluetooth Classic game controller through [Bluepad32](https://github.com/ricardoquesada/bluepad32):
Switch Pro Controller or a single Joy-Con held sideways.

Status: LED smoke test passed on hardware. Arcade drive example not yet tested on a car.

## What changes vs. stock MicroBlocks

- New env `esp32_gamepad` on the Bluepad32 Arduino core 4.1.0 (arduino-esp32 2.0.17, same as stock).
- New file `vm/gamepadPrims.cpp`, wired in through the existing board hooks. Its prims are
  registered in the `hid` set (as `gamepad...`), because the stock IDE only compiles calls to
  prim sets it already knows; BLE HID isn't available in this build anyway.
- One-line hook: `boardHooks.h` (enable hooks for `GAMEPAD_BP32`).
- `netPrims.cpp`: `MB_NO_WIFI` guards so WiFi can be compiled out (without that, static RAM overflows by ~6 KB).

## Known limits

- **No wireless (BLE) programming**: program over USB only. BTstack owns Bluetooth, so NimBLE is out.
- **No WiFi, MQTT, WebSocket, ESP-NOW blocks**: they report "no WiFi".
- Exactly one controller. New connections are blocked while one is connected.
- Buttons are named by their printed letters. Pro Controller: A right, B bottom, X top, Y left.
  Single Joy-Con held sideways: A bottom, B left, X right, Y top (left Joy-Con: same positions).
  SL/SR are `l`/`r`.
- Rumble does nothing on a Joy-Con in our tests; use the player lights for feedback.
- New controllers can pair only in the first 60 s after power-on (or after `forget`), until one
  connects. Known controllers reconnect at any time.
- Don't accept the IDE's **"update firmware"** offer; it would replace this firmware with stock.

## Build (Docker, nothing installed on the Mac)

From the folder that contains `smallvm/`:

    docker build -t esp-mb-dev .devcontainer
    docker run --rm -v "$PWD/smallvm":/work -v esp-mb-pio-bp32:/pio -w /work esp-mb-dev pio run -e esp32_gamepad

Use a separate PlatformIO volume (`esp-mb-pio-bp32`): the Bluepad32 core has the same package
name as the stock core and would otherwise replace it.

## Flash (from the Mac; Docker can't reach USB on macOS)

Image: `esp32_gamepad-merged.bin`, flash at offset **0x0**. Erasing first clears old pairings
and any MicroBlocks program stored on the board.

**Option A, browser (no install):** Chrome or Edge → https://espressif.github.io/esptool-js/ →
Connect (baud 921600) → Erase Flash → add file at address `0x0` → Program.

**Option B, esptool in a throwaway venv:**

    python3 -m venv .venv-flash && .venv-flash/bin/pip install esptool
    ls /dev/cu.*                      # find the board, e.g. /dev/cu.usbserial-0001
    .venv-flash/bin/esptool --chip esp32 --port /dev/cu.usbserial-0001 erase-flash
    .venv-flash/bin/esptool --chip esp32 --port /dev/cu.usbserial-0001 --baud 921600 write-flash 0x0 esp32_gamepad-merged.bin

Or the four separate files: `0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin`.
If the port does not show up, hold BOOT while pressing EN/RST.

## Pairing

Hold the small **sync** button on the controller (top edge of the Pro Controller, between SL and
SR on a Joy-Con) until the player lights run back and forth. When connected, player light 1 stays on.
Afterwards the controller reconnects by pressing any button. `gamepad forget paired controllers`
clears all pairings.

## Examples

- `examples/Gamepad LED test.ubp`: LED on GPIO 2 follows the stick, A full on, B rumble; shows free RAM.
- `examples/Gamepad arcade drive.ubp`: sumo car with two DC motors on a plain DRV8833 board
  (`Car Motors (DRV8833).ubl`). Left motor IN3/IN4 = GPIO 32/33, right motor IN1/IN2 = GPIO 25/26.
  Left stick up drives, sideways turns (left = forward + turn, right = forward - turn), speed 60,
  hold A for turbo 100. Hold SL / SR (Joy-Con rail) to run the left / right motor forward.
  Press X to attack: a servo on GPIO 27 swings from restAngle (-60) to attackAngle (60). Hold Y to spin. Hold + (or -) and circle the stick to calibrate its reach; saved per controller
  (by `gamepad address`) in a file on the board. Motors stop and the servo returns to rest when the
  controller is not connected. If a wheel turns the wrong way, swap its two pin numbers in the
  script (or its two motor wires).

## Hardware test checklist (LED smoke test)

LED + ~220 Ω resistor from GPIO 2 to GND (or use the board LED if it has one on GPIO 2;
change `ledPin` in the script otherwise).

1. [ ] Flash, open MicroBlocks IDE, connect over USB. Board shows as ESP32.
2. [ ] File → Open → `examples/Gamepad LED test.ubp`. Click the green flag. LED blinks (not connected).
3. [ ] Pair the controller (above). LED stops blinking; player light 1 on the controller is lit.
4. [ ] Speech bubble shows model name (e.g. "Switch Pro"), stick values, and two RAM numbers. **Write down the RAM numbers.**
5. [ ] Left stick up/down dims the LED. Stick centered: LED off (deadzone). Stick values reach ±100.
6. [ ] Hold A (right button): LED full on. Press B (bottom): controller rumbles.
7. [ ] Turn the controller off: bubble goes empty, LED blinks again. Press a button: it reconnects.
8. [ ] With one controller connected, try to pair a second one: it must not connect.
9. [ ] Unplug USB and power from batteries: program still runs, controller reconnects.
10. [ ] Repeat 3–7 with a single Joy-Con held sideways.
