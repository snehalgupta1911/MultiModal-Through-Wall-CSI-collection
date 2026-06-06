#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include "esp_wifi.h"

// ✅ Confirmed real MAC from ESP-NOW test
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8_t dataPayload[128];
uint32_t seqNum = 0;

void setup() {
    Serial.begin(115200);
    delay(2000);

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(500);

    Serial.println("==========================================");
    Serial.print("  Transmitter MAC: ");
    Serial.println(WiFi.macAddress());
    Serial.println("==========================================");

    // Lock to channel 1
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    uint8_t ch; wifi_second_chan_t sch;
    esp_wifi_get_channel(&ch, &sch);
    Serial.print("Locked to channel: ");
    Serial.println(ch);

    // Fill payload with fixed pattern
    memset(dataPayload, 0xAB, sizeof(dataPayload));

    if (esp_now_init() != ESP_OK) {
        Serial.println("ERROR: ESP-NOW init failed");
        return;
    }

    esp_now_peer_info_t peerInfo;
    memset(&peerInfo, 0, sizeof(peerInfo));
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 1;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("ERROR: Failed to add peer");
        return;
    }

    Serial.println("Broadcasting at 50Hz...");
}

void loop() {
    // Embed sequence number in first 4 bytes
    dataPayload[0] = (seqNum >> 24) & 0xFF;
    dataPayload[1] = (seqNum >> 16) & 0xFF;
    dataPayload[2] = (seqNum >> 8)  & 0xFF;
    dataPayload[3] = (seqNum)       & 0xFF;
    seqNum++;

    esp_now_send(broadcastAddress, dataPayload, sizeof(dataPayload));
    delay(20); // 50Hz
}
