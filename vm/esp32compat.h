// esp32compat.h - Arduino-ESP32 2.x API on top of Arduino-ESP32 3.x (ESP-IDF 5)
//
// Arduino-ESP32 3.x changed the LEDC (PWM) API from channels to pins and the
// hardware timer API from (timer number, prescaler) to a tick frequency.
// MicroBlocks' ESP32 code is written against the 2.x API. Including this header
// after Arduino.h maps the 2.x calls used by the VM onto the 3.x API, so the
// rest of the code is unchanged. With Arduino-ESP32 2.x it does nothing.
//
// Careful: in 3.x ledcWrite() takes a pin, in 2.x a channel. Both compile, so the
// mapping below (channel -> attached pin) is what keeps analogWrite() correct.

#ifndef ESP32COMPAT_H
#define ESP32COMPAT_H

#if defined(ESP32)

#include <esp_idf_version.h>

#if ESP_IDF_VERSION_MAJOR >= 5

#include <Arduino.h>
#include "esp_rom_gpio.h"

// LEDC (PWM)

#define MB_LEDC_CHANNELS 16

static int8_t mbLedcPin[MB_LEDC_CHANNELS] = {
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
static uint32_t mbLedcFreq[MB_LEDC_CHANNELS];
static uint8_t mbLedcBits[MB_LEDC_CHANNELS];

static inline uint32_t mb_ledcSetup(uint8_t channel, uint32_t freq, uint8_t bits) {
	// 2.x: configure a channel. 3.x configures when a pin is attached, so remember the settings.
	if (channel >= MB_LEDC_CHANNELS) return 0;
	mbLedcFreq[channel] = freq;
	mbLedcBits[channel] = bits;
	return freq;
}

static inline void mb_ledcAttachPin(uint8_t pin, uint8_t channel) {
	if (channel >= MB_LEDC_CHANNELS) return;
	if (mbLedcPin[channel] >= 0) ledcDetach(mbLedcPin[channel]);
	if (ledcAttachChannel(pin, mbLedcFreq[channel], mbLedcBits[channel], channel)) {
		mbLedcPin[channel] = pin;
	}
}

static inline void mb_ledcDetachPin(uint8_t pin) {
	for (int i = 0; i < MB_LEDC_CHANNELS; i++) {
		if (mbLedcPin[i] == pin) mbLedcPin[i] = -1;
	}
	ledcDetach(pin);
}

static inline void mb_ledcWrite(uint8_t channel, uint32_t duty) {
	if ((channel < MB_LEDC_CHANNELS) && (mbLedcPin[channel] >= 0)) ledcWrite(mbLedcPin[channel], duty);
}

static inline uint32_t mb_ledcWriteTone(uint8_t channel, uint32_t freq) {
	if ((channel < MB_LEDC_CHANNELS) && (mbLedcPin[channel] >= 0)) return ledcWriteTone(mbLedcPin[channel], freq);
	return 0;
}

#define ledcSetup mb_ledcSetup
#define ledcAttachPin mb_ledcAttachPin
#define ledcDetachPin mb_ledcDetachPin
#define ledcWrite mb_ledcWrite
#define ledcWriteTone mb_ledcWriteTone

// Hardware timers

static inline hw_timer_t *mb_timerBegin(uint8_t num, uint16_t divider, bool countUp) {
	// 2.x: timer number and prescaler of the 80 MHz APB clock. 3.x picks a free timer itself.
	(void) num; (void) countUp;
	return timerBegin(80000000 / divider);
}

static inline void mb_timerAttachInterrupt(hw_timer_t *timer, void (*fn)(void), bool edge) {
	(void) edge;
	timerAttachInterrupt(timer, fn);
}

static inline void mb_timerAlarmWrite(hw_timer_t *timer, uint64_t ticks, bool autoreload) {
	timerAlarm(timer, ticks, autoreload, 0);
}

static inline void mb_timerAlarmEnable(hw_timer_t *timer) { (void) timer; } // timerAlarm() enables it

#define timerBegin mb_timerBegin
#define timerAttachInterrupt mb_timerAttachInterrupt
#define timerAlarmWrite mb_timerAlarmWrite
#define timerAlarmEnable mb_timerAlarmEnable

// GPIO matrix

#define gpio_matrix_out(pin, signal, invert, oenInvert) \
	esp_rom_gpio_connect_out_signal((pin), (signal), (invert), (oenInvert))

#endif // ESP_IDF_VERSION_MAJOR >= 5
#endif // ESP32
#endif // ESP32COMPAT_H
