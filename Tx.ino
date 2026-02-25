#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>


#define MQ2_PIN 34


uint8_t receiverMAC[] = {0x68, 0x25, 0xDD, 0x33, 0xF0, 0x3C};


typedef struct GasData {
  int gasLevel;
} GasData;


GasData outgoingData;
esp_now_peer_info_t peerInfo;


//  Corrected callback signature
void onDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("[TX] Delivery: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "SUCCESS" : "FAIL");
}


void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);


  if (esp_now_init() != ESP_OK) {
    Serial.println("[TX] ESP-NOW init failed!");
    return;
  }


  esp_now_register_send_cb(onDataSent);


  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;


  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("[TX] Failed to add peer!");
    return;
  }


  Serial.println("[TX] Ready.");
}


void loop() {
  outgoingData.gasLevel = analogRead(MQ2_PIN);


  esp_err_t result = esp_now_send(receiverMAC,
                                   (uint8_t *)&outgoingData,
                                   sizeof(outgoingData));


  Serial.print("[TX] Gas Level: ");
  Serial.print(outgoingData.gasLevel);
  Serial.print(" | Send status: ");
  Serial.println(result == ESP_OK ? "Queued OK" : "Send Error");


  delay(500);
}
