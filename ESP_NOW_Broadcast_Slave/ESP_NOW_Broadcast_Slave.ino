#include "ESP32_NOW.h"
#include "WiFi.h"
#include <ESP32Servo.h>
#include <esp_mac.h>  // For the MAC2STR and MACSTR macros
#include <vector>

/* Definitions */

#define ESPNOW_WIFI_CHANNEL 6

// The elevation servo (standard)
Servo elevationServo;
const int elevationServoPin = 18;
int elevationMoveDir = 0;  // -1 = down, 0 = stop, 1 = up
unsigned long lastElevationUpdate = 0;
const int elevationUpdateInterval = 100;  // Move every 100ms

// The heading servo (continuous)
Servo headingServo;
const int headingServoPin = 17;

int elevationAngle = 0;

/* Classes */

// Creating a new class that inherits from the ESP_NOW_Peer class is required.

class ESP_NOW_Peer_Class : public ESP_NOW_Peer {
public:
  // Constructor of the class
  ESP_NOW_Peer_Class(const uint8_t *mac_addr, uint8_t channel, wifi_interface_t iface, const uint8_t *lmk)
    : ESP_NOW_Peer(mac_addr, channel, iface, lmk) {}

  // Destructor of the class
  ~ESP_NOW_Peer_Class() {}

  // Function to register the master peer
  bool add_peer() {
    if (!add()) {
      log_e("Failed to register the broadcast peer");
      return false;
    }
    return true;
  }

  // Function to print the received messages from the master
  void onReceive(const uint8_t *data, size_t len, bool broadcast) {
    if (len != sizeof(int)) {
      Serial.println("Unexpected data length");
      return;
    }

    int receivedData;
    memcpy(&receivedData, data, sizeof(int));

    Serial.printf("Received integer: %d\n", receivedData);

    if (receivedData == 1) {
      headingServo.write(0);  // Spin CW
    } else if (receivedData == 2) {
      headingServo.write(180);  // Spin CCW
    } else if (receivedData == 3) {
      elevationMoveDir = 1;  // Start increasing elevation
    } else if (receivedData == 4) {
      elevationMoveDir = -1;  // Start decreasing elevation
    } else {
      headingServo.write(92);  // Default to stop
      elevationMoveDir = 0;
    }
  }
};

/* Global Variables */

// List of all the masters. It will be populated when a new master is registered
std::vector<ESP_NOW_Peer_Class> masters;

/* Callbacks */

// Callback called when an unknown peer sends a message
void register_new_master(const esp_now_recv_info_t *info, const uint8_t *data, int len, void *arg) {
  if (memcmp(info->des_addr, ESP_NOW.BROADCAST_ADDR, 6) == 0) {
    Serial.printf("Unknown peer " MACSTR " sent a broadcast message\n", MAC2STR(info->src_addr));
    Serial.println("Registering the peer as a master");

    ESP_NOW_Peer_Class new_master(info->src_addr, ESPNOW_WIFI_CHANNEL, WIFI_IF_STA, NULL);

    masters.push_back(new_master);
    if (!masters.back().add_peer()) {
      Serial.println("Failed to register the new master");
      return;
    }
  } else {
    // The slave will only receive broadcast messages
    log_v("Received a unicast message from " MACSTR, MAC2STR(info->src_addr));
    log_v("Igorning the message");
  }
}

/* Main */

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  pinMode(18, OUTPUT);
  pinMode(5, OUTPUT);
  pinMode(17, OUTPUT);

  headingServo.attach(headingServoPin, 500, 2400);      // Continuous rotation
  elevationServo.attach(elevationServoPin, 500, 2400);  // 180-degree servo
  headingServo.write(92);                               // Stop heading servo initially
  elevationServo.write(elevationAngle);                 // Set initial angle

  // Initialize the Wi-Fi module
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(ESPNOW_WIFI_CHANNEL);
  while (!WiFi.STA.started()) {
    delay(100);
  }

  Serial.println("ESP-NOW Example - Broadcast Slave");
  Serial.println("Wi-Fi parameters:");
  Serial.println("  Mode: STA");
  Serial.println("  MAC Address: " + WiFi.macAddress());
  Serial.printf("  Channel: %d\n", ESPNOW_WIFI_CHANNEL);

  // Initialize the ESP-NOW protocol
  if (!ESP_NOW.begin()) {
    Serial.println("Failed to initialize ESP-NOW");
    Serial.println("Reeboting in 5 seconds...");
    delay(5000);
    ESP.restart();
  }

  // Register the new peer callback
  ESP_NOW.onNewPeer(register_new_master, NULL);

  Serial.println("Setup complete. Waiting for a master to broadcast a message...");
}

void loop() {
  unsigned long now = millis();

  if (elevationMoveDir != 0 && now - lastElevationUpdate >= elevationUpdateInterval) {
    elevationAngle += elevationMoveDir * 2;  // Change step if needed
    elevationAngle = constrain(elevationAngle, 0, 90);  // Clamp between 0 and 90
    elevationServo.write(elevationAngle);
    Serial.printf("Elevation angle: %d\n", elevationAngle);
    lastElevationUpdate = now;
  }

  delay(1);
}
