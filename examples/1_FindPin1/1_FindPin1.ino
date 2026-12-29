// STEP 1: find pin 1 of the screen's plug with no meter and NO POWER on the screen.
// Wire only these four (leave the 5 V wire off):
//   screen 9 -> GND     screen 5 -> GPIO 25     screen 7 -> GPIO 33     screen 8 -> GPIO 32
// Open the Serial Monitor at 115200 and PRESS the knob.
//   "PRESS" shows up = this is the right corner.   Nothing = move the wires to the other corner and press again.
// Trust the press, not the turn: with the two rows swapped, turning still looked right on our bench.
const int PINS[3] = {25, 33, 32};
const char *NAMES[3] = {"PRESS   (screen pin 5)", "knob    (screen pin 7)", "knob    (screen pin 8)"};
int last[3];

void setup() {
    Serial.begin(115200);
    for (int i = 0; i < 3; i++) { pinMode(PINS[i], INPUT_PULLUP); last[i] = HIGH; }
    delay(300);
    Serial.println("\nPress the knob.");
}

void loop() {
    for (int i = 0; i < 3; i++) {
        int now = digitalRead(PINS[i]);
        if (now != last[i]) { last[i] = now; Serial.printf("%s %s\n", NAMES[i], now ? "open" : "closed"); }
    }
    delay(2);
}
