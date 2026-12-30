/* SerialConsole: BasicExample.ino
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025 Kaden Burgart (actuvon)
 *
*/

#include <GCSerialConsole.h>
#include <Adafruit_NeoPixel.h>
#include <string.h>

#define NUM_RINGS 6
#define NUM_PIXELS 60
#define LED_BRIGHTNESS 50

const int ledPins[NUM_RINGS] = { A0, A1, 15, 16, 14, 11 };

Adafruit_NeoPixel rings[NUM_RINGS] = {
	Adafruit_NeoPixel(NUM_PIXELS, ledPins[0], NEO_GRBW + NEO_KHZ800),
	Adafruit_NeoPixel(NUM_PIXELS, ledPins[1], NEO_GRBW + NEO_KHZ800),
	Adafruit_NeoPixel(NUM_PIXELS, ledPins[2], NEO_GRBW + NEO_KHZ800),
	Adafruit_NeoPixel(NUM_PIXELS, ledPins[3], NEO_GRBW + NEO_KHZ800),
	Adafruit_NeoPixel(NUM_PIXELS, ledPins[4], NEO_GRBW + NEO_KHZ800),
	Adafruit_NeoPixel(NUM_PIXELS, ledPins[5], NEO_GRBW + NEO_KHZ800)
};

SerialConsoleConfig consoleConfig() {
	SerialConsoleConfig cfg;
	cfg.deviceid = "SARAH-LED-CONTROLLER-01";
	cfg.numCommands = 6;
	// cfg.echoFullCommand = false;
	return cfg;
}

SerialConsole console(consoleConfig());

void setup() {
	Serial.begin(115200);
	while (!Serial) {}  // Not necessary but helps catch errors from the library itself

	console.AddCommand("led.1", cmd_led, "LED ring #1");
	console.AddCommand("led.2", cmd_led, "LED ring #2");
	console.AddCommand("led.3", cmd_led, "LED ring #3");
	console.AddCommand("led.4", cmd_led, "LED ring #4");
	console.AddCommand("led.5", cmd_led, "LED ring #5");
	console.AddCommand("led.6", cmd_led, "LED ring #6");

	for (int i = 0; i < NUM_RINGS; i++) {
		rings[i].begin();
		rings[i].clear();
		rings[i].setBrightness(LED_BRIGHTNESS);
		rings[i].show();
	}
}

void loop() {
	// Process serial commands as they come in
	console.Listen();
}

void setRingColor(int ring, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
	rings[ring].fill(rings[ring].Color(r, g, b, w));
	rings[ring].show();
}

void cmd_led() {
  int led = console.Arguments[1][4] - '1'; // get 4th character of the arg which is the LED number
  if (strcmp(console.Arguments[2], "true") == 0) {
    setRingColor(led, 0, 0, 0, 255);
  } 
  else if (strcmp(console.Arguments[2], "false") == 0) {
    setRingColor(led, 0, 0, 0, 0);
  }
}
	
