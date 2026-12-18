#include "Espnow.h"
unsigned long LastMsgtime;
void InitESPNow(void) {//esp-now初始化
  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel((wifi_second_chan_t)3, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  if (esp_now_init() == ESP_OK) {
    Serial.println("ESPNow Init Success");
  }
  else {
    Serial.println("ESPNow Init Failed");
    ESP.restart();
  }
  esp_now_peer_info_t peerInfo = {};
  memcpy(&peerInfo.peer_addr, broadcastAddress, 6);
  if (!esp_now_is_peer_exist(broadcastAddress))
  {
    esp_err_t result;
    result = esp_now_add_peer(&peerInfo);
    if (result != ESP_OK)
    {
      Serial.printf("Failed to add broadcast peer: %s\n", esp_err_to_name(result));
    }
  }
}

void sendData(const uint8_t  *data, uint16_t len) {
  esp_now_send(broadcastAddress, data, len);
}

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {//数据发送完成回调函数
}
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *data, int data_len) {//数据接受完成回调函数，将数据写入到扬声器I2S中
  if (data_len <= 0 || data_len > 128) return;
  LastMsgtime = millis();
  digitalWrite(LED , HIGH);
  for (int i = 0; i < data_len; i++)//接收到信息后转换为16bit，补充左右声道，写入到I2S
  {
    recive_16bit[i] = (data[i] - 128) * 32;
    output_16bit[i * 2 ] = recive_16bit[i];
    output_16bit[i * 2 + 1] = recive_16bit[i];
  }
  I2Swrite(output_16bit,data_len);
}
