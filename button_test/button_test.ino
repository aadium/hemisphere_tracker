#include <ESP32Servo.h>

// --- Button pin assignments ---
const int buttonIncHeading = 25;
const int buttonDecHeading = 26;
const int buttonIncElevation = 32;
const int buttonDecElevation = 33;

// --- State variables ---
int heading = 0;          // 0 - 359
int elevation = 90;       // 0 - 180
bool canIncreaseElevation = true;
bool canDecreaseElevation = true;

// --- Setup ---
void setup() {
  // Initialize button pins with internal pull-ups
  pinMode(buttonIncHeading, INPUT_PULLUP);
  pinMode(buttonDecHeading, INPUT_PULLUP);
  pinMode(buttonIncElevation, INPUT_PULLUP);
  pinMode(buttonDecElevation, INPUT_PULLUP);

  Serial.begin(115200); // ESP32 default fast baud rate
}

// --- Main loop ---
void loop() {
  // Handle heading changes
  if (digitalRead(buttonIncHeading) == LOW) {
    heading = (heading + 1) % 360;
    delay(100); // Debounce
  }

  if (digitalRead(buttonDecHeading) == LOW) {
    heading = (heading - 1 + 360) % 360;
    delay(100); // Debounce
  }

  // Handle elevation changes
  if (digitalRead(buttonIncElevation) == LOW && canIncreaseElevation) {
    elevation++;
    if (elevation >= 180) {
      elevation = 180;
      canIncreaseElevation = false;
      canDecreaseElevation = true;
    }
    delay(100); // Debounce
  }

  if (digitalRead(buttonDecElevation) == LOW && canDecreaseElevation) {
    elevation--;
    if (elevation <= 0) {
      elevation = 0;
      canDecreaseElevation = false;
      canIncreaseElevation = true;
    }
    delay(100); // Debounce
  }

  // Debug output
  Serial.print("Heading: ");
  Serial.print(heading);
  Serial.print(" | Elevation: ");
  Serial.println(elevation);
}
