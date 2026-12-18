#ifndef _MQTT_H
#define _MQTT_H
#include "Audioi2s.h"
#include <PubSubClient.h>
#include <WiFi.h>

// A、B 使用相反的收发主题。多组设备请为每组设置独立前缀。
#define PUBTOPIC "intercom/B"
#define SUBTOPIC "intercom/A"

extern bool sub_flag;
extern unsigned long lastMsgtime;
extern PubSubClient mqttClient;

void wifiInt();
void connectMQTTserver();
void subscribeTopic();
void pubMQTTmsg();//音频话题
void receiveCallback(char* topic, uint8_t* payload, unsigned int length);

#endif
