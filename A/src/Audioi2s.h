#ifndef _AUDIOI2S_
#define _AUDIOI2S_

#include <stdint.h>
#include <Arduino.h>
#include <driver/i2s.h>

#define BTN 21  //发送引脚
#define LED 2   //LED指示
#define MOD 5   //模式配置

#define SAMPLE_RATE 16000
#define CHECK(err)   if (err != ESP_OK) {Serial.printf("Failed installing driver: %d\n", err);while (true);}

const i2s_port_t REC_I2S_PORT = I2S_NUM_0;
const i2s_port_t SPK_I2S_PORT = I2S_NUM_1;

extern int32_t *samples_32bit;//读出来的原始32位数据，长度128
extern int16_t *samples_16bit;//转换后的16位数据，长度128
extern uint8_t *samples_8bit ;//转换后的8位数据，长度128
extern int16_t *recive_16bit;//接收后转换的16位数据，长度128
extern int16_t *output_16bit;//发送给扬声器的16位数据，长度256
extern unsigned long lastMsgtime;//回调函数中时间戳
extern int samples_read;//全局变量发MQTT
extern byte Mode_flag; //模式选择，1为MQTT公网机, 0为ESPNOW局域网机

void I2SInit();
int I2Sread(int16_t *samples, int count);
void covert_bit(int16_t *temp_samples_16bit,uint8_t*temp_samples_8bit,uint8_t len );
void I2Swrite(int16_t *samples, int count);

#endif
