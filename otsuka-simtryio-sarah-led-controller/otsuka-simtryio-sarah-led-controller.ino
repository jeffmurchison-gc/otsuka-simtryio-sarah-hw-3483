#include <GCSerialConsole.h>
#include <Adafruit_NeoPixel.h>
#include <string.h>

#define NUM_RINGS 6
#define NUM_PIXELS 60
#define LED_BRIGHTNESS 50

const int ledPins[NUM_RINGS] = { A0, A1, 15, 16, 14, 11 };

// Store the colour for each ring (4 bytes per ring)
struct RingColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t w;
};

RingColor ringColors[NUM_RINGS] = {0};

// Only ONE NeoPixel object and buffer is allocated
Adafruit_NeoPixel rings(NUM_PIXELS, ledPins[0], NEO_GRBW + NEO_KHZ800);

SerialConsoleConfig consoleConfig() {
    SerialConsoleConfig cfg;
    cfg.deviceid = "SARAH-LED-CONTROLLER-01";
    cfg.numCommands = 6;
    cfg.echoFullCommand = true;
    return cfg;
}

SerialConsole console(consoleConfig());

void setup() {
    Serial.begin(115200);
    while (!Serial) {}

    Serial.println("Starting...");

    console.AddCommand("led", cmd_led, "LED ring #1");

    // Initialize the shared NeoPixel buffer
    rings.begin();
    rings.setBrightness(LED_BRIGHTNESS);

    // Initialize all six physical rings as off
    for (int i = 0; i < NUM_RINGS; i++) {
        rings.setPin(ledPins[i]);
        rings.clear();
        rings.show();
    }

    Serial.println("All rings initialized");
}

void loop() {
    // Process serial commands as they come in
    console.Listen();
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
        ringColors[ring].w
    ));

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

    // Update the physical ring
    showRing(ring);

    Serial.println("done");
}

void cmd_led() {
    int led = atoi(console.Arguments[3]) - 1;

    Serial.println(led);

    if (led < 0 || led >= NUM_RINGS) {
        Serial.println("Invalid LED ring");
        return;
    }

    if (strcmp(console.Arguments[2], "true") == 0) {
        setRingColor(led, 0, 0, 0, 255);
    }
    else if (strcmp(console.Arguments[2], "false") == 0) {
        setRingColor(led, 0, 0, 0, 0);
    }
}
