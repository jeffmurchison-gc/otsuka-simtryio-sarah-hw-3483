#include <GCSerialConsole.h>
#include <Adafruit_NeoPixel.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#define NUM_RINGS 6
#define NUM_PIXELS 60
#define LED_BRIGHTNESS 255

const int ledPins[NUM_RINGS] = { A0, A1, 15, 16, 14, 11 };

// Store the colour for each ring (4 bytes per ring)
struct RingColor {
  uint8_t r;
  uint8_t g;
  uint8_t b;
  uint8_t w;
};

RingColor ringColors[NUM_RINGS] = { 0 };

// Store the fade information for each ring
struct RingFade {
  RingColor start;
  RingColor target;
  uint32_t startTime;
  uint32_t duration;
  bool active;
};

RingFade fades[NUM_RINGS] = { 0 };

// Only ONE NeoPixel object and buffer is allocated
Adafruit_NeoPixel rings(NUM_PIXELS, ledPins[0], NEO_GRBW + NEO_KHZ800);

SerialConsoleConfig consoleConfig() {
  SerialConsoleConfig cfg;
  cfg.deviceid = "SARAH-LED-CONTROLLER-01";
  cfg.numCommands = 6;

  // Allow enough space for all eight command arguments
  cfg.maxNumArgs = 8;

  // Allow enough space for the complete serial message
  cfg.maxFullLineLength = 80;

  // cfg.echoFullCommand = true;
  return cfg;
}

SerialConsole console(consoleConfig());

void setup() {
  Serial.begin(115200);
  while (!Serial) {}

  Serial.println("Starting...");

  console.AddCommand("led.1", cmd_led, "LED ring #1");
  console.AddCommand("led.2", cmd_led, "LED ring #2");
  console.AddCommand("led.3", cmd_led, "LED ring #3");
  console.AddCommand("led.4", cmd_led, "LED ring #4");
  console.AddCommand("led.5", cmd_led, "LED ring #5");
  console.AddCommand("led.6", cmd_led, "LED ring #6");

  // Initialize the shared NeoPixel buffer
  rings.begin();
  rings.setBrightness(LED_BRIGHTNESS);

  // Initialize all six physical rings as off
  for (int i = 0; i < NUM_RINGS; i++) {
    rings.setPin(ledPins[i]);
    rings.clear();
    rings.show();

    ringColors[i] = { 0, 0, 0, 0 };
    fades[i].active = false;
  }

  Serial.println("All rings initialized");
}

void loop() {
  // Process serial commands as they come in
  console.Listen();

  // Update any active fades
  updateFades();
}

// Display the stored colour for a selected ring
void showRing(int ring) {
  if (ring < 0 || ring >= NUM_RINGS) {
    return;
  }

  // Change the output pin to the selected ring
  rings.setPin(ledPins[ring]);

  // Fill the shared buffer with that ring's colour
  rings.fill(rings.Color(
    ringColors[ring].r,
    ringColors[ring].g,
    ringColors[ring].b,
    ringColors[ring].w));

  // Send the data to the selected ring
  rings.show();
}

void setRingColor(int ring, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
  if (ring < 0 || ring >= NUM_RINGS) {
    Serial.println("Invalid ring");
    return;
  }

  // Remember this ring's colour independently
  ringColors[ring].r = r;
  ringColors[ring].g = g;
  ringColors[ring].b = b;
  ringColors[ring].w = w;

  // Stop any active fade
  fades[ring].active = false;

  // Update the physical ring
  showRing(ring);

  Serial.println("done");
}

// Parse an unsigned integer argument
// Supports values up to 4294967295
bool parseUint32(const char *arg, uint32_t &value) {
  if (arg == NULL || *arg == '\0') {
    return false;
  }

  value = 0;

  while (*arg) {
    if (*arg < '0' || *arg > '9') {
      return false;
    }

    uint8_t digit = *arg - '0';

    // Check for overflow before multiplying
    if (value > (0xFFFFFFFFUL - digit) / 10UL) {
      return false;
    }

    value = (value * 10UL) + digit;
    arg++;
  }

  return true;
}

// Update the current colour of an individual ring's fade
// Returns true if the colour has changed
bool updateRingFade(int ring) {
  if (!fades[ring].active) {
    return false;
  }

  RingFade &fade = fades[ring];

  uint32_t elapsed = millis() - fade.startTime;

  // Check whether the fade has completed
  if (elapsed >= fade.duration) {
    ringColors[ring] = fade.target;
    fade.active = false;

    return true;
  }

  // Calculate fade progress
  float progress = (float)elapsed / (float)fade.duration;

  // Calculate the current RGBW values
  RingColor newColor;

  newColor.r = fade.start.r + (int)((fade.target.r - (int)fade.start.r) * progress);
  newColor.g = fade.start.g + (int)((fade.target.g - (int)fade.start.g) * progress);
  newColor.b = fade.start.b + (int)((fade.target.b - (int)fade.start.b) * progress);
  newColor.w = fade.start.w + (int)((fade.target.w - (int)fade.start.w) * progress);

  // Check whether the colour has actually changed
  bool changed =
    newColor.r != ringColors[ring].r ||
    newColor.g != ringColors[ring].g ||
    newColor.b != ringColors[ring].b ||
    newColor.w != ringColors[ring].w;

  // Store the updated colour
  ringColors[ring] = newColor;

  return changed;
}

// Set a new fade target for a ring
void setFadeTarget(int ring, uint8_t r, uint8_t g, uint8_t b, uint8_t w, uint32_t duration) {

  // Update the current colour first in case another fade is running
  if (fades[ring].active && updateRingFade(ring)) {
    showRing(ring);
  }

  RingFade &fade = fades[ring];

  // Store the current colour as the fade starting point
  fade.start = ringColors[ring];

  // Store the target colour
  fade.target = { r, g, b, w };

  fade.startTime = millis();
  fade.duration = duration;

  if (duration == 0) {
    // No fade time means change immediately
    setRingColor(ring, r, g, b, w);
  } else {
    fade.active = true;
  }
}

// Update all active fades
void updateFades() {
  for (int i = 0; i < NUM_RINGS; i++) {
    if (fades[i].active) {

      // Only transmit when the colour has changed
      if (updateRingFade(i)) {
        showRing(i);
      }
    }
  }
}

// Process LED commands
void cmd_led() {
  int led = console.Arguments[1][4] - '1';  // get 4th character of the arg which is the LED number
  Serial.println(led);

  if (led < 0 || led >= NUM_RINGS) {
    Serial.println("Invalid LED ring");
    return;
  }

  if (strcmp(console.Arguments[2], "true") == 0 ||
      strcmp(console.Arguments[2], "false") == 0) {

    bool turnOn = strcmp(console.Arguments[2], "true") == 0;

    // Default colour is white
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t w = 255;

    // Default fade time is zero (immediate)
    uint32_t fadeTime = 0;

    // Check the number of arguments received
    if (console.ArgCount != 3 &&
        console.ArgCount != 7 &&
        console.ArgCount != 8) {

      Serial.println("Invalid number of arguments");
      return;
    }

    // Read RGBW arguments if supplied
    if (console.ArgCount >= 7) {

      uint32_t red, green, blue, white;

      // Validate all four RGBW values
      if (!parseUint32(console.Arguments[3], red) ||
          !parseUint32(console.Arguments[4], green) ||
          !parseUint32(console.Arguments[5], blue) ||
          !parseUint32(console.Arguments[6], white) ||
          red > 255 || green > 255 || blue > 255 || white > 255) {

        Serial.println("Invalid RGBW values");
        return;
      }

      r = red;
      g = green;
      b = blue;
      w = white;
    }

    // Read fade duration if supplied
    if (console.ArgCount == 8) {
      if (!parseUint32(console.Arguments[7], fadeTime)) {
        Serial.println("Invalid fade time");
        return;
      }
    }

    // Set the target colour
    if (turnOn) {
      setFadeTarget(led, r, g, b, w, fadeTime);
    } else {
      // Turn off the ring, optionally fading
      setFadeTarget(led, 0, 0, 0, 0, fadeTime);
    }
  }
}
