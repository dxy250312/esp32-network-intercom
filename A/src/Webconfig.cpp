#include <WiFi.h>
#include <SPIFFS.h>
#include <WebServer.h>
#include <Arduino.h>
#include "Webconfig.h"
#include "Audioi2s.h"
#define CONFIG_PIN 21
WebServer  esp32_server(80);  //声明一个 WebServer 的对象，对象的名称为 esp32_server//设置网络服务器响应HTTP请求的端口号为 80
IPAddress staticIP(192,168,4,1);//用户联网IP
IPAddress gateway(192,168,4,1);//网关
IPAddress subnet(255,255,255,0);//子网掩码
//配网模式静态IP设置

String WEBNAME ,WEBKEY , MQTTSEVER;
void handleConfig()  //输入参数后 客户端 服务端 交互
{
// 从浏览器发送的信息中获取控制数值（字符串格式）
  String value1 = esp32_server.arg("value1");
  String value2 = esp32_server.arg("value2");
  String value3 = esp32_server.arg("value3");
  String config_msg = '$'+ value1 +'#'+'%'+ value2 +'#'+'&'+ value3 +'#';//写入闪存的信息

  // 配置文件用 # 分隔字段。
  if (!value1.length() || !value3.length() || value1.indexOf('#') >= 0 ||
      value2.indexOf('#') >= 0 || value3.indexOf('#') >= 0) {
    esp32_server.send(400, "text/plain; charset=utf-8", "请填写 Wi-Fi 名称与服务器，字段不能包含 #。");
    return;
  }
  File dataFile = SPIFFS.open("/config.txt", "w");
  if (!dataFile || dataFile.print(config_msg) != config_msg.length()) {
    esp32_server.send(500, "text/plain; charset=utf-8", "配置写入失败");
    return;
  }
  dataFile.close();
  digitalWrite(LED, HIGH);
  esp32_server.send(200, "text/plain; charset=utf-8", "已保存，请松开按键并重启。");
}

void handleUserRequest() {
  File page = SPIFFS.open("/index.html", "r");
  if (!page) {
    esp32_server.send(404, "text/plain; charset=utf-8", "请先上传 SPIFFS 文件系统镜像。");
    return;
  }
  esp32_server.streamFile(page, "text/html; charset=utf-8");
  page.close();
}

void webconfig(){
    if(digitalRead(CONFIG_PIN) == LOW){
      delay(20);//上电瞬间电平不稳定，防误进判断，延时20ms再次判断
      if( digitalRead(CONFIG_PIN) == LOW){
        Serial.print("进入配网模式");
        if(SPIFFS.begin()){                       // 启动闪存文件系统
        Serial.println("SPIFFS Started.");
        } else {
          Serial.println("SPIFFS Failed to Start.");
        }
        WiFi.mode(WIFI_AP);
        if(!WiFi.softAPConfig(staticIP,gateway,subnet))//配置静态IP
        Serial.println("AP config failed");
        char setupKey[17];
        snprintf(setupKey, sizeof(setupKey), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
        if (!WiFi.softAP("ESP32-Intercom", setupKey)) {
          ESP.restart();
          return;
        }
        Serial.printf("ESP32-Intercom 配网临时口令: %s\n", setupKey);
        Serial.println(WiFi.softAPIP());
        esp32_server.on("/", HTTP_GET, handleUserRequest);
        esp32_server.on("/index.html", HTTP_GET, handleUserRequest);
        esp32_server.on("/config", HTTP_POST, handleConfig);
        esp32_server.begin();  //启动网络服务器

        Serial.println("HTTP server started");
        while(true){ //保持客户端响应
          esp32_server.handleClient();
        }
      }
    }
  }
void configread(){
  if(!SPIFFS.begin()){
    Serial.println("初始化SPIFFS失败！");
    return;
  }
  File file = SPIFFS.open("/config.txt");
  if(!file){
    Serial.println("无法打开文件进行读取");
    return;
  }
  Serial.println("网络配置:");
  while(file.available()){
    // Serial.println(file.read());
    char ctrlName = file.read();
    switch(ctrlName){
      case '$':
        WEBNAME = file.readStringUntil('#');//
      break;
      case '%':
        WEBKEY= file.readStringUntil('#');
      break;
      case '&':
        MQTTSEVER = file.readStringUntil('#');
      break;
    }
   }
   file.close();
}
