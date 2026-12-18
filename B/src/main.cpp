/**********************************************************************
进入配网模式时需要长按对讲按钮按键，否则有几率重启
*************************************************************************/
#include <Arduino.h>
#include <PubSubClient.h> //MQTT库
#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <esp_now.h>
#include "Webconfig.h"
#include "Audioi2s.h"
#include "Mqtt.h"
#include "Espnow.h"
#define SERIAL_TEST // 通过串口查看临时配网口令

void setup(void)
{
#ifdef SERIAL_TEST
  Serial.begin(115200); // 串口波特率设置
#endif
  pinMode(BTN, INPUT_PULLUP); // 发送引脚/网络配置引脚，配网时需长按
  pinMode(LED, OUTPUT);       // 指示灯引脚
  pinMode(MOD, INPUT_PULLUP); // 模式设置引脚

  webconfig();  // 是否进入配网
  configread(); // 读取WiFi配置，MQTT服务器信息
  delay(10);    // 选择进入MQTT/ESPNOW
  // if(digitalRead(MOD) == 0){//进入mqtt
  // // if(1){
  //     Mode_flag = 1;
  //     Serial.println("start MQTT!");
  //     Serial.println("Connecting to WiFi");
  //     wifiInt();//连接WIFI
  //     connectMQTTserver();
  //   }
  // else {//进入espnow
  //     Mode_flag = 0;
  //     Serial.println("start EspNow!");
  //     InitESPNow();//ESP-NOW初始化
  //     esp_now_register_send_cb(OnDataSent);//绑定发射和接受回调函数
  //     esp_now_register_recv_cb(OnDataRecv);
  //     Serial.println("InitESPNow over!");
  //   }

  Mode_flag = 1;
  Serial.println("start MQTT!");
  Serial.println("Connecting to WiFi");
  wifiInt(); // 连接WIFI
  connectMQTTserver();

  I2SInit(); // I2S初始化
  Serial.println("I2SInit over!");
  Serial.println("init end!");
  pinMode(LED, OUTPUT);       // 指示灯引脚
  pinMode(MOD, INPUT_PULLUP); // 模式设置引脚
  digitalWrite(LED, LOW);
}

void loop(void)
{
  while (Mode_flag == 1)
  { // mqtt模式
    if (mqttClient.connected())
    {                    // 如果开发板成功连接服务器
      mqttClient.loop(); // 处理信息以及心跳
    }
    else
    {                      // 如果开发板未能成功连接服务器
      connectMQTTserver(); // 则尝试连接服务器
    }
    if (digitalRead(BTN) == LOW && !sub_flag)
    {
      digitalWrite(LED, HIGH);                               // 发射开灯
      samples_read = I2Sread(samples_16bit, 128);            // 读取数据
      covert_bit(samples_16bit, samples_8bit, samples_read); // 发送时转换为8位
      pubMQTTmsg();                                          // 发送MQTT数据
    }
    else if (sub_flag == 1)
    { // 接收数据在MQTT回调中, 优先级高于发
      if (millis() - lastMsgtime > 100)
      {                                    // 接收时间差
        i2s_zero_dma_buffer(SPK_I2S_PORT); // 清空DMA中缓存的数据
        digitalWrite(LED, LOW);
        sub_flag = 0; //
      }
    }
    else
    {                         // 不在收也不在发
      digitalWrite(LED, LOW); // 关灯
    }

  }

  while (Mode_flag == 0)
  { // espnow模式
    if (digitalRead(BTN) == 0 && digitalRead(LED) == 0)
    {                                                        // 按下按键发射数据
      digitalWrite(LED, HIGH);                               // 发射开灯
      int samples_read = I2Sread(samples_16bit, 128);        // 读取数据
      covert_bit(samples_16bit, samples_8bit, samples_read); // 发送时转换为8位
      sendData(samples_8bit, samples_read);                  // 发射数据
      //      delay(8);//稳定8ms(1/16000 *128 = 8ms)发一次，不加此延时，即16ms连续发两个包，第二个包容易丢（接收来不及处理）。
    }
    else
    { // 接收数据，接收部分在ESPNOW回调函数中
      //      Serial.println(millis()-LastMsgtime);
      if (millis() - LastMsgtime > 80)
      {                                    // 发送时间差
        i2s_zero_dma_buffer(SPK_I2S_PORT); // 清空DMA中缓存的数据，你可以尝试一下不清空（注释这行）是什么效果
        digitalWrite(LED, LOW);
      }
    }
  }
}
