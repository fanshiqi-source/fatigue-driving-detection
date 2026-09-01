#ifndef __WIFI_H
#define __WIFI_H

#include "stm32f10x.h"
#include "delay.h"
#include "my1680.h"
#include "beep.h"
#include "rtc.h"

// WiFi 2.4G频段配置
#define WIFI_NAME "F666"          // WiFi账号（必须2.4G频段，避免中文和特殊符号）
#define WIFI_PASWD "12345678"     // WiFi密码
#define S_IP    "192.168.163.14"  // 运行PC端程序的电脑IP（局域网）
#define S_PORT  6666              // TCP服务器端口（和PC端保持一致）

#define MAX_TEST_SIZE     10
#define WIFI_MAX_BUFF_SIZE 4096
#define RXMAX  1024

#define HAL_Delay(x)  Delay_nms(x)

enum{
  WIFI_ACK_OK,
  WIFI_ACK_ERROR
};

typedef struct{
  uint8_t  rxbuff[RXMAX];     // 接收数据缓冲区
  uint16_t rxcount;           // 已接收字节数
  uint8_t  rxover;            // 一帧接收完成标志
  uint8_t  txbuff[RXMAX];     // 发送数据缓冲区
  uint8_t  is_fatigue_detected;  // 疲劳状态标志（1疲劳，0正常）
} __MESSAGE;

extern __MESSAGE wifimessage;

extern uint8_t  wifi_data;
extern uint16_t wifi_recv_count;
extern uint16_t wifi_recv_len;
extern uint8_t  wifi_SendData_buff[WIFI_MAX_BUFF_SIZE];
extern uint8_t  wifi_RecvData_buff[WIFI_MAX_BUFF_SIZE];

void     Wifi_Config(void);
void     Wifi_SendStr(char *str);
void     Wifi_SendBuff(uint8_t *buff, uint16_t len);
char   * FindStr(char *dest, char *src, uint16_t retry_nms);
void     Wifi_CloseTransmission(void);
uint8_t  Wifi_OpenTransmission(void);
void     Clear_BuffData(void);
uint8_t  Wifi_ConnectServer(char *mode, char *ip, uint16_t port);
uint8_t  Wifi_Initialization(char *SSID, char *PWD);
void     DatatoBaFa(void);
uint16_t Get_Socket_Data(void);
void     Wifi_Data_Parse(void);
int      extractTime(const char *recvData);

#endif
