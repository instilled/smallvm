/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// gamepadPrims.cpp - Bluetooth gamepad primitives (Bluepad32) for the esp32_gamepad env
//
// Only built when GAMEPAD_BP32 is defined. That env uses the Bluepad32 Arduino core, in which
// BTstack owns Bluetooth, so NimBLE (BLE_IDE) and WiFi (MB_NO_WIFI) are compiled out.
// Hooks into the VM only through boardHooks.h; all of these run on the VM thread.
//
// Exactly one controller is accepted. New connections are blocked while it is connected
// and allowed again when it disconnects.
//
// Buttons are named by Nintendo position: a = right, b = bottom, x = top, y = left.
// (Bluepad32 reports them by Xbox position, so they are translated here.)

#if defined(GAMEPAD_BP32)

#include <Arduino.h>
#include <Bluepad32.h>
#include <esp_heap_caps.h>
#include <string.h>

#include "mem.h"
#include "interp.h"

#if __has_include(<controller/uni_gamepad.h>)
	// Bluepad32 5.x: the core's model names include Switch 2 controllers
	// (the Arduino layer's own name table does not)
	#include <controller/uni_gamepad.h>
	#define BP32_CORE_MODEL_NAMES 1
#endif

static String modelName(ControllerPtr ctl) {
	#if defined(BP32_CORE_MODEL_NAMES)
		return String(uni_gamepad_get_model_name(ctl->getProperties().type));
	#else
		return ctl->getModelName();
	#endif
}

#define DEADZONE 10 // percent of stick travel ignored around the center

static ControllerPtr pad = nullptr;
static bool sidewaysJoyCon = false; // single Joy-Con: name buttons by their printed letters

// Pairing window: new controllers can pair only during the first PAIRING_MS after power-on
// (and after 'forget'), until a controller connects. Controllers that paired with this car
// before can always reconnect. Stops a free car from grabbing other kids' controllers.
#define PAIRING_MS 60000
static bool pairingOpen = false;
static uint32_t pairingEnd = 0;

static void setPairing(bool open) {
	pairingOpen = open;
	if (open) pairingEnd = millis() + PAIRING_MS;
	BP32.enableNewBluetoothConnections(open);
}

static void onConnected(ControllerPtr ctl) {
	if (pad && (pad != ctl)) { ctl->disconnect(); return; } // already have one
	pad = ctl;
	setPairing(false);
	String model = modelName(ctl);
	sidewaysJoyCon = (model.indexOf("JoyCon Right") >= 0) || (model.indexOf("JoyCon Left") >= 0);
	ctl->setPlayerLEDs(0x01);
}

static void onDisconnected(ControllerPtr ctl) {
	if (ctl != pad) return;
	pad = nullptr; // only known controllers can reconnect (pairing opens after power-on)
}

static inline bool padReady() { return pad && pad->isConnected() && pad->isGamepad(); }

static int scaleAxis(int raw, bool invert) {
	// Map Bluepad32's -512..511 to -100..100 with a deadzone; up and right are positive.
	int v = (raw * 100) / 512;
	if (invert) v = -v;
	if (v > 100) v = 100;
	if (v < -100) v = -100;
	if ((v > -DEADZONE) && (v < DEADZONE)) return 0;
	// rescale so the output still reaches +/-100 outside the deadzone
	return (v > 0) ? ((v - DEADZONE) * 100) / (100 - DEADZONE) : ((v + DEADZONE) * 100) / (100 - DEADZONE);
}

static bool isRightStick(int argCount, OBJ *args) {
	if (argCount < 1) return false;
	if (isInt(args[0])) return obj2int(args[0]) == 2;
	if (IS_TYPE(args[0], StringType)) return 0 == strcmp(obj2str(args[0]), "right");
	return false;
}

// Primitives

static OBJ primConnected(int argCount, OBJ *args) {
	return padReady() ? trueObj : falseObj;
}

static OBJ primStickX(int argCount, OBJ *args) {
	if (!padReady()) return int2obj(0);
	return int2obj(scaleAxis(isRightStick(argCount, args) ? pad->axisRX() : pad->axisX(), false));
}

static OBJ primStickY(int argCount, OBJ *args) {
	if (!padReady()) return int2obj(0);
	return int2obj(scaleAxis(isRightStick(argCount, args) ? pad->axisRY() : pad->axisY(), true));
}

static OBJ primButton(int argCount, OBJ *args) {
	if ((argCount < 1) || !IS_TYPE(args[0], StringType)) return fail(needsStringError);
	if (!padReady()) return falseObj;
	const char *n = obj2str(args[0]);
	uint16_t b = pad->buttons();
	uint16_t m = pad->miscButtons();
	uint8_t d = pad->dpad();
	bool down = false;
	// Bluepad32 reports face buttons by position (BUTTON_A south, B east, X west, Y north).
	// Pro Controller letters: A east, B south, X north, Y west.
	// Single Joy-Con held sideways (as printed on the right Joy-Con): A south, B west, X east, Y north;
	// a left Joy-Con (arrows instead of letters) uses the same positions.
	if (0 == strcmp(n, "a")) down = b & (sidewaysJoyCon ? BUTTON_A : BUTTON_B);
	else if (0 == strcmp(n, "b")) down = b & (sidewaysJoyCon ? BUTTON_X : BUTTON_A);
	else if (0 == strcmp(n, "x")) down = b & (sidewaysJoyCon ? BUTTON_B : BUTTON_Y);
	else if (0 == strcmp(n, "y")) down = b & (sidewaysJoyCon ? BUTTON_Y : BUTTON_X);
	else if (0 == strcmp(n, "l")) down = b & BUTTON_SHOULDER_L;
	else if (0 == strcmp(n, "r")) down = b & BUTTON_SHOULDER_R;
	else if (0 == strcmp(n, "zl")) down = b & BUTTON_TRIGGER_L;
	else if (0 == strcmp(n, "zr")) down = b & BUTTON_TRIGGER_R;
	else if (0 == strcmp(n, "plus")) down = m & MISC_BUTTON_START;
	else if (0 == strcmp(n, "minus")) down = m & MISC_BUTTON_SELECT;
	else if (0 == strcmp(n, "home")) down = m & MISC_BUTTON_SYSTEM;
	else if (0 == strcmp(n, "capture")) down = m & MISC_BUTTON_CAPTURE;
	else if (0 == strcmp(n, "up")) down = d & DPAD_UP;
	else if (0 == strcmp(n, "down")) down = d & DPAD_DOWN;
	else if (0 == strcmp(n, "left")) down = d & DPAD_LEFT;
	else if (0 == strcmp(n, "right")) down = d & DPAD_RIGHT;
	else if (0 == strcmp(n, "any")) down = b || m || d;
	return down ? trueObj : falseObj;
}

static OBJ primDpad(int argCount, OBJ *args) {
	// Returns "up", "down", "left", "right", "up-left", etc., or "" when not pressed.
	const char *s = "";
	if (padReady()) {
		static const char *names[16] = {
			"", "up", "down", "", "right", "up-right", "down-right", "",
			"left", "up-left", "down-left", "", "", "", "", "" };
		s = names[pad->dpad() & 0x0F];
	}
	return newStringFromBytes(s, strlen(s));
}

static OBJ primSetLEDs(int argCount, OBJ *args) {
	// Bitmask of the four player LEDs (1 = first LED ... 15 = all four).
	if ((argCount < 1) || !isInt(args[0])) return fail(needsIntegerError);
	if (padReady()) pad->setPlayerLEDs(obj2int(args[0]) & 0x0F);
	return falseObj;
}

static OBJ primRumble(int argCount, OBJ *args) {
	int ms = ((argCount > 0) && isInt(args[0])) ? obj2int(args[0]) : 200;
	if (ms < 0) ms = 0;
	if (ms > 2000) ms = 2000;
	// Ignore requests while a rumble is still playing, so a loop can't flood the
	// controller's output queue.
	static uint32_t rumbleEnd = 0;
	uint32_t now = millis();
	if ((int32_t) (now - rumbleEnd) < 0) return falseObj;
	rumbleEnd = now + ms;
	if (padReady()) pad->playDualRumble(0, ms, 0xFF, 0xFF); // full strength: Joy-Con rumble is hard to feel otherwise
	return falseObj;
}

static OBJ primForget(int argCount, OBJ *args) {
	// Forget all paired controllers and drop the current one.
	BP32.forgetBluetoothKeys();
	if (pad) pad->disconnect();
	setPairing(true); // open pairing right away, otherwise no controller could connect
	return falseObj;
}

static OBJ primModel(int argCount, OBJ *args) {
	if (!padReady()) return newStringFromBytes("", 0);
	String s = modelName(pad);
	return newStringFromBytes(s.c_str(), s.length());
}

static OBJ primAddress(int argCount, OBJ *args) {
	// Bluetooth address of the connected controller as 12 hex digits ("" if none),
	// so a program can keep settings per controller.
	if (!padReady()) return newStringFromBytes("", 0);
	ControllerProperties p = pad->getProperties();
	char s[13];
	snprintf(s, sizeof(s), "%02x%02x%02x%02x%02x%02x",
		p.btaddr[0], p.btaddr[1], p.btaddr[2], p.btaddr[3], p.btaddr[4], p.btaddr[5]);
	return newStringFromBytes(s, 12);
}

static OBJ primFreeHeap(int argCount, OBJ *args) {
	// Debug: free internal RAM in bytes (argument "largest" for the largest free block).
	if ((argCount > 0) && IS_TYPE(args[0], StringType) && (0 == strcmp(obj2str(args[0]), "largest"))) {
		return int2obj(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
	}
	return int2obj(heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

static PrimEntry entries[] = {
	{"gamepadConnected", primConnected},
	{"gamepadStickX", primStickX},
	{"gamepadStickY", primStickY},
	{"gamepadButton", primButton},
	{"gamepadDpad", primDpad},
	{"gamepadSetLEDs", primSetLEDs},
	{"gamepadRumble", primRumble},
	{"gamepadForget", primForget},
	{"gamepadModel", primModel},
	{"gamepadAddress", primAddress},
	{"gamepadFreeHeap", primFreeHeap},
};

// Board hooks (see boardHooks.h)

void boardInit() {
	BP32.setup(&onConnected, &onDisconnected);
	BP32.enableVirtualDevice(false);
	setPairing(true); // pairing window after power-on
}

void boardAddPrims() {
	// Registered as the "hid" set: the IDE only compiles calls to prim sets it knows by name,
	// and BLE HID (keyboard/mouse) is not available in this build anyway. The board hooks keep
	// the original hid entries as a fallback.
	addPrimitiveSet(HIDPrims, "hid", sizeof(entries) / sizeof(PrimEntry), entries);
}

void boardPoll() {
	// Fetch controller state and run the connect/disconnect callbacks. boardPoll() runs
	// thousands of times a second; calling update() that often starves the Bluetooth task
	// on core 0 and trips the task watchdog. Controllers report at most every ~8 ms.
	static uint32_t lastUpdate = 0;
	uint32_t now = millis();
	if ((now - lastUpdate) < 10) return;
	lastUpdate = now;
	if (pairingOpen && ((int32_t) (now - pairingEnd) >= 0)) {
		setPairing(false);
	}
	BP32.update();
}

void boardStopAll() {
	if (padReady()) pad->playDualRumble(0, 0, 0, 0);
}

void boardIDEConnectionChanged(int isConnected) { }

int boardStartAtBoot() { return true; }

#endif // GAMEPAD_BP32
