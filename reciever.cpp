#include <Arduino.h>
#include <WiFi.h>
#include "esp_wifi.h"
#include <string.h>

// ✅ Confirmed transmitter MAC from ESP-NOW test
const uint8_t TX_MAC[6] = {0x20, 0x6E, 0xF1, 0x30, 0x9B, 0x6C};

uint32_t totalFrames = 0;
uint32_t lastFrames  = 0;
uint32_t lastReport  = 0;

void csi_rx_cb(void *ctx, wifi_csi_info_t *info) {
    if (!info || !info->buf) return;

    // GATE 1: Only our transmitter MAC
    if (memcmp(info->mac, TX_MAC, 6) != 0) return;

    int rssi = info->rx_ctrl.rssi;
    int len  = info->len;

    // GATE 2: RSSI range
    if (rssi < -75 || rssi > -25) return;

    // GATE 3: Length
    if (len != 128) return;

    // GATE 4: Drop multicast
    if (info->mac[0] == 0x01 || info->mac[0] == 0x33) return;

    int8_t *csi_buf = info->buf;
    totalFrames++;

    // Format: CSI_DATA,frame,rssi,noise,len,I Q,I Q,...
    Serial.print("CSI_DATA,");
    Serial.print(totalFrames);
    Serial.print(",");
    Serial.print(rssi);
    Serial.print(",");
    Serial.print(info->rx_ctrl.noise_floor);
    Serial.print(",");
    Serial.print(len);
    Serial.print(",");

    for (int i = 0; i < len; i += 2) {
        Serial.print(csi_buf[i]);
        Serial.print(" ");
        Serial.print(csi_buf[i + 1]);
        if (i < len - 2) Serial.print(",");
    }
    Serial.println();
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n--- CSI Receiver ---");

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(1000);

    // Lock to channel 1
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    uint8_t ch; wifi_second_chan_t sch;
    esp_wifi_get_channel(&ch, &sch);
    Serial.print("Locked to channel: ");
    Serial.println(ch);

    // Configure CSI
    esp_wifi_set_csi(false);

    wifi_csi_config_t csi_config;
    memset(&csi_config, 0, sizeof(wifi_csi_config_t));
    csi_config.lltf_en           = true;
    csi_config.htltf_en          = false;
    csi_config.stbc_htltf2_en    = false;
    csi_config.ltf_merge_en      = false;
    csi_config.channel_filter_en = true;
    csi_config.manu_scale        = false;

    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(csi_rx_cb, NULL));

    // Promiscuous before CSI enable
    esp_wifi_set_promiscuous(true);
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));

    Serial.print("Receiver MAC: ");
    Serial.println(WiFi.macAddress());
    Serial.print("Filtering for: ");
    for (int i = 0; i < 6; i++) {
        Serial.printf("%02X", TX_MAC[i]);
        if (i < 5) Serial.print(":");
    }
    Serial.println();
    Serial.println("Waiting for CSI data...");
}

void loop() {
    if (millis() - lastReport > 5000) {
        uint32_t newFrames = totalFrames - lastFrames;
        Serial.print("STATS,total=");
        Serial.print(totalFrames);
        Serial.print(",last5s=");
        Serial.print(newFrames);
        Serial.print("frames,rate=");
        Serial.print(newFrames / 5);
        Serial.println("fps");
        lastFrames = totalFrames;
        lastReport = millis();
    }
    delay(100);
}
