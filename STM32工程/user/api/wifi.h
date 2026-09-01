#ifndef __WIFI_H
#define __WIFI_H

#include "stm32f10x.h"
#include "delay.h"
#include "my1680.h"
#include "beep.h"
#include "rtc.h"
//wifi用2.4G频段
#define WIFI_NAME "F666"			//Wifi名称
#define WIFI_PASWD "12345678"	//Wifi密码
#define PRIVATE_KEY "4ae22719b5fb48c2ad2de96371ac3386"	//巴法云私钥
#define SUBJECT "xinlv"					//主题名字，英文
#define S_IP "192.168.163.14"
#define S_PORT 6666
#define MAX_TEST_SIZE	10
#define WIFI_MAX_BUFF_SIZE	4096
#define RXMAX  1024

#define HAL_Delay(x)  Delay_nms(x)

#define WIFIAPDATAADDR     0x00  //存放手机APP发送过来的数据


enum{
WIFI_ACK_OK,WIFI_ACK_ERROR
};

typedef struct{
	uint8_t rxbuff[RXMAX];//接收数据缓存
	uint16_t rxcount;   //接收的数量
	uint8_t rxover;   //接受完成标志
	uint8_t txbuff[RXMAX];//接收数据缓存
	uint8_t is_fatigue_detected;
}__MESSAGE;

extern __MESSAGE wifimessage;


//解析结果结构体
typedef struct {
    uint16_t pan_angle;   // 左右舵机角度（AXXX）
    uint16_t tilt_angle;  // 上下舵机角度（YXXX）
    uint8_t valid;        // 数据是否有效（1=有效，0=无效）
} ServoAngles;


extern uint8_t wifi_data;
extern uint16_t wifi_recv_count;
extern uint16_t wifi_recv_len;
extern uint8_t wifi_SendData_buff[WIFI_MAX_BUFF_SIZE];
extern uint8_t wifi_RecvData_buff[WIFI_MAX_BUFF_SIZE];


void Wifi_Config(void);
void Wifi_SendStr(char * str);
void Wifi_SendBuff(uint8_t * buff, uint16_t len);
char * FindStr(char* dest, char* src, uint16_t retry_nms);
void Wifi_CloseTransmission(void);
uint8_t Wifi_OpenTransmission(void);
void Clear_BuffData(void);
uint8_t Wifi_ConnectServer(char* mode, char* ip, uint16_t port);
ServoAngles parse_servo_data(uint8_t *buff);
uint8_t Wifi_Initialization(char * SSID, char * PWD);
void DatatoBaFa(void);
uint16_t Get_Socket_Data(void);
void Wifi_Data_Parse(void);
int extractTime(const char *recvData);
#endif
