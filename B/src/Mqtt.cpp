#include "Mqtt.h"
#include "Webconfig.h"

bool sub_flag = false;
unsigned long lastMsgtime;//ESPNOW 中是LastMsgname

WiFiClient wifiClient;//建立WiFi客户端对象
PubSubClient mqttClient(wifiClient);//建立MQTT客户端对象

void wifiInt()
{
  const char* ssid = WEBNAME.c_str();//
  const char* key = WEBKEY.c_str();//

  WiFi.mode(WIFI_STA);//设置为无线终端模式
  WiFi.begin(ssid, key);//连接WIFI
  while (WiFi.status() != WL_CONNECTED) // 判断WIFI是否连接
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected");
  IPAddress localIp = WiFi.localIP();//输出本地IP
  Serial.print(localIp);
}



void subscribeTopic() {
  if (!mqttClient.subscribe(SUBTOPIC)) {
    mqttClient.disconnect();
  }
}

void pubMQTTmsg() {
  if (samples_read > 0 && samples_read <= 128) {
    mqttClient.publish(PUBTOPIC, samples_8bit, samples_read);
  }
}

void connectMQTTserver(){
  const char* mqttServer = MQTTSEVER.c_str();//
  // 根据ESP32的MAC地址生成客户端ID（避免与其它ESP32的客户端ID重名）
  String clientId = "esp32-" + WiFi.macAddress();

  mqttClient.setServer(mqttServer, 1883);//设置MQTT服务器和MQTT端口
  mqttClient.setCallback(receiveCallback);//设置接收回调函数，收到消息即跳转到回调函数处理
// 连接MQTT服务器
  if (mqttClient.connect(clientId.c_str())) {
    Serial.println("MQTT Server Connected.");//调试串口输出隐藏
    Serial.println("Server Address:");
//    Serial.println(mqttServer);
    Serial.println("ClientId: ");
    Serial.println(clientId);
    subscribeTopic();
  } else {
    Serial.print("MQTT Server Connect Failed. Client State:");
    Serial.println(mqttClient.state());
    delay(3000);
  }
}
// 仅播放对端的语音帧。发送由本机按键控制。
void receiveCallback(char* topic, uint8_t* payload, unsigned int length) {
  if (strcmp(topic, SUBTOPIC) != 0 || length == 0 || length > 128) return;
  digitalWrite(LED, HIGH);
  sub_flag = true;
  for (unsigned int i = 0; i < length; i++) {
    recive_16bit[i] = (payload[i] - 128) * 32;
    output_16bit[i * 2] = recive_16bit[i];
    output_16bit[i * 2 + 1] = recive_16bit[i];
  }
  I2Swrite(output_16bit, length);
  lastMsgtime = millis();
}
