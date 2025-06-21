#include "ESP32_NOW.h"
#include "WiFi.h"

#include <esp_mac.h>  // For the MAC2STR and MACSTR macros

/* Definitions */

#define ESPNOW_WIFI_CHANNEL 6

struct ServoData {
  int headingMoveDir;    // -1 = CCW, 0 = stop, 1 = CW
  int elevationMoveDir;  // -1 = down, 0 = stop, 1 = up
  bool aimLock;
};

/* Classes */

// Creating a new class that inherits from the ESP_NOW_Peer class is required.

class ESP_NOW_Broadcast_Peer : public ESP_NOW_Peer {
public:
  // Constructor of the class using the broadcast address
  ESP_NOW_Broadcast_Peer(uint8_t channel, wifi_interface_t iface, const uint8_t *lmk)
    : ESP_NOW_Peer(ESP_NOW.BROADCAST_ADDR, channel, iface, lmk) {}

  // Destructor of the class
  ~ESP_NOW_Broadcast_Peer() {
    remove();
  }

  // Function to properly initialize the ESP-NOW and register the broadcast peer
  bool begin() {
    if (!ESP_NOW.begin() || !add()) {
      log_e("Failed to initialize ESP-NOW or register the broadcast peer");
      return false;
    }
    return true;
  }

  // Function to send a message to all devices within the network
  bool send_message(const uint8_t *data, size_t len) {
    if (!send(data, len)) {
      log_e("Failed to broadcast message");
      return false;
    }
    return true;
  }
};

/* Global Variables */

uint32_t msg_count = 0;
int prevHeading = 0;
int prevElevation = 0;
bool prevAimLock = 0;
const int incHeadingBtn = 18;
const int decHeadingBtn = 19;
const int incElevationBtn = 22;
const int decElevationBtn = 23;
const int aimLockBtn = 21;
bool isAimLocked = 0;
bool lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Create a broadcast peer object
ESP_NOW_Broadcast_Peer broadcast_peer(ESPNOW_WIFI_CHANNEL, WIFI_IF_STA, NULL);

/* Main */

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  // Initialize the Wi-Fi module
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(ESPNOW_WIFI_CHANNEL);
  while (!WiFi.STA.started()) {
    delay(100);
  }

  Serial.println("ESP-NOW Example - Broadcast Master");
  Serial.println("Wi-Fi parameters:");
  Serial.println("  Mode: STA");
  Serial.println("  MAC Address: " + WiFi.macAddress());
  Serial.printf("  Channel: %d\n", ESPNOW_WIFI_CHANNEL);

  pinMode(incHeadingBtn, INPUT_PULLUP);
  pinMode(decHeadingBtn, INPUT_PULLUP);
  pinMode(aimLockBtn, INPUT_PULLUP);
  pinMode(incElevationBtn, INPUT_PULLUP);
  pinMode(decElevationBtn, INPUT_PULLUP);

  // Register the broadcast peer
  if (!broadcast_peer.begin()) {
    Serial.println("Failed to initialize broadcast peer");
    Serial.println("Reebooting in 5 seconds...");
    delay(5000);
    ESP.restart();
  }

  Serial.println("Setup complete. Broadcasting messages every 5 seconds.");
}

static bool lastAimLockBtnState = HIGH;

void loop() {
  ServoData servoData;  
  servoData.headingMoveDir = (digitalRead(incHeadingBtn) == LOW) ? 1 : (digitalRead(decHeadingBtn) == LOW) ? -1
                                                                                                           : 0;
  servoData.elevationMoveDir = (digitalRead(incElevationBtn) == LOW) ? 1 : (digitalRead(decElevationBtn) == LOW) ? -1
                                                                                                                 : 0;
  bool currentState = digitalRead(aimLockBtn);

  if (lastAimLockBtnState == HIGH && currentState == LOW) {
    isAimLocked = !isAimLocked;
    Serial.printf("Aim lock toggled. Now: %s\n", isAimLocked ? "ON" : "OFF");
  }

  lastAimLockBtnState = currentState;

  servoData.aimLock = isAimLocked;

  if (servoData.headingMoveDir != prevHeading || servoData.elevationMoveDir != prevElevation || servoData.aimLock != prevAimLock) {
    Serial.printf("Broadcasting message: Heading = %d, Elevation = %d\n", servoData.headingMoveDir, servoData.elevationMoveDir, servoData.aimLock);
    if (!broadcast_peer.send_message((uint8_t *)&servoData, sizeof(servoData))) {
      Serial.println("Failed to broadcast message");
    }
    prevHeading = servoData.headingMoveDir;
    prevElevation = servoData.elevationMoveDir;
    prevAimLock = servoData.aimLock;
  }

  delay(1);  // Small delay to avoid flooding
}