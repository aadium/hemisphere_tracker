#include "ESP32_NOW.h"
#include "WiFi.h"
#include <ESP32Servo.h>
#include <esp_mac.h>
#include <vector>

/* Definitions */

#define ESPNOW_WIFI_CHANNEL 6

struct ServoData {
  int headingMoveDir;    // -1 = CCW, 0 = stop, 1 = CW
  int elevationMoveDir;  // -1 = down, 0 = stop, 1 = up
  bool aimLock;
};

// The elevation servo (standard)
Servo elevationServo;
const int elevationServoPin = 18;
int elevationMoveDir = 0;
unsigned long lastElevationUpdate = 0;
const int elevationUpdateInterval = 5;

Servo headingServo;
const int headingServoPin = 17;
int elevationAngle = 0;

bool isAimLocked = false;
const int aimLockLED = 5;

/* Classes */

class ESP_NOW_Peer_Class : public ESP_NOW_Peer {
public:
  ESP_NOW_Peer_Class(const uint8_t *mac_addr, uint8_t channel, wifi_interface_t iface, const uint8_t *lmk)
    : ESP_NOW_Peer(mac_addr, channel, iface, lmk) {}

  ~ESP_NOW_Peer_Class() {}

  bool add_peer() {
    if (!add()) {
      log_e("Failed to register the broadcast peer");
      return false;
    }
    return true;
  }

  void onReceive(const uint8_t *data, size_t len, bool broadcast) {
    if (len != sizeof(ServoData)) {
      Serial.println("Unexpected data length");
      return;
    }

    ServoData receivedData;
    memcpy(&receivedData, data, sizeof(ServoData));

    Serial.printf("Received: Heading = %d, Elevation = %d, AimLock = %s\n",
                  receivedData.headingMoveDir,
                  receivedData.elevationMoveDir,
                  receivedData.aimLock ? "ON" : "OFF");

    isAimLocked = receivedData.aimLock;
    digitalWrite(aimLockLED, isAimLocked ? HIGH : LOW);

    if (!isAimLocked) {
      headingServo.write(receivedData.headingMoveDir == 1 ? 0 :
                         receivedData.headingMoveDir == -1 ? 180 : 92);
      elevationMoveDir = receivedData.elevationMoveDir;
    } else {
      headingServo.write(92);
      elevationMoveDir = 0;
    }
  }
};

/* Globals */

std::vector<ESP_NOW_Peer_Class> masters;

/* Callbacks */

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
    log_v("Received a unicast message from " MACSTR, MAC2STR(info->src_addr));
    log_v("Ignoring the message");
  }
}

/* Setup */

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  pinMode(elevationServoPin, OUTPUT);
  pinMode(headingServoPin, OUTPUT);
  pinMode(aimLockLED, OUTPUT);

  headingServo.attach(headingServoPin, 500, 2400);
  elevationServo.attach(elevationServoPin, 500, 2400);
  headingServo.write(92);
  elevationServo.write(elevationAngle);

  WiFi.mode(WIFI_STA);
  WiFi.setChannel(ESPNOW_WIFI_CHANNEL);
  while (!WiFi.STA.started()) delay(100);

  Serial.println("ESP-NOW Example - Broadcast Slave");
  Serial.printf("MAC Address: %s\n", WiFi.macAddress().c_str());
  Serial.printf("Channel: %d\n", ESPNOW_WIFI_CHANNEL);

  if (!ESP_NOW.begin()) {
    Serial.println("Failed to initialize ESP-NOW. Rebooting...");
    delay(5000);
    ESP.restart();
  }

  ESP_NOW.onNewPeer(register_new_master, NULL);
  Serial.println("Setup complete. Waiting for messages...");
}

/* Loop */

void loop() {
  unsigned long now = millis();

  if (elevationMoveDir != 0 && now - lastElevationUpdate >= elevationUpdateInterval) {
    elevationAngle += elevationMoveDir;
    elevationAngle = constrain(elevationAngle, 0, 90);
    elevationServo.write(elevationAngle);
    Serial.printf("Elevation angle: %d\n", elevationAngle);
    lastElevationUpdate = now;
  }

  delay(1);
}