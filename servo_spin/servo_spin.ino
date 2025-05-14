#include <ESP32Servo.h>

// --- Pin assignments ---
const int buttonIncHeading = 25;
const int buttonDecHeading = 26;
const int buttonIncElevation = 32;
const int buttonDecElevation = 33;

const int headingServoPin = 2;
const int elevationServoPin = 15;
const int lockInterruptPin = 27;
const int lockLEDpin = 14;
bool isLocked = false;

// --- Servo objects ---
Servo headingServo;
Servo elevationServo;

// --- Position tracking ---
int elevationAngle = 0;
int prevElevationAngle = 0;

void handleInterrupt() {
  isLocked = !isLocked;
}

void setup() {
  pinMode(buttonIncHeading, INPUT_PULLUP);
  pinMode(buttonDecHeading, INPUT_PULLUP);
  pinMode(buttonIncElevation, INPUT_PULLUP);
  pinMode(buttonDecElevation, INPUT_PULLUP);
  pinMode(lockInterruptPin, INPUT_PULLUP);
  pinMode(lockLEDpin, OUTPUT);

  headingServo.attach(headingServoPin, 500, 2400);    // Continuous rotation
  elevationServo.attach(elevationServoPin, 500, 2400); // 180-degree servo
  attachInterrupt(digitalPinToInterrupt(lockInterruptPin), handleInterrupt, FALLING);

  headingServo.write(92);  // Stop heading servo initially
  elevationServo.write(elevationAngle); // Set initial angle

  Serial.begin(115200);
}

void loop() {
  // --- Heading control (continuous servo) ---
  if (digitalRead(buttonIncHeading) == LOW) {
    headingServo.write(0);   // Spin CW
  } else if (digitalRead(buttonDecHeading) == LOW) {
    headingServo.write(180); // Spin CCW
  } else {
    headingServo.write(92);  // Stop
  }

  // --- Elevation control (positional servo) ---
  bool elevationChanged = false;

  if (digitalRead(buttonIncElevation) == LOW) {
    elevationAngle = min(90, elevationAngle + 1);
    elevationChanged = true;
    delay(5);
  } else if (digitalRead(buttonDecElevation) == LOW) {
    elevationAngle = max(0, elevationAngle - 1);
    elevationChanged = true;
    delay(5);
  }

  if (elevationChanged && elevationAngle != prevElevationAngle) {
    elevationServo.write(elevationAngle);
    prevElevationAngle = elevationAngle;
  }

  if (isLocked) {
    digitalWrite(lockLEDpin, HIGH);
  } else {
    digitalWrite(lockLEDpin, LOW);
  }
}
