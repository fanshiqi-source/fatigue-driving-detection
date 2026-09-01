#include "stm32f10x.h"
#include "delay.h"
#include "stdio.h"
#include "string.h"
#include "led.h"
#include "key.h"
#include "usart1.h"
#include "bsp_lcd.h"
#include "dht11.h"
#include "beep.h"
#include "rgb.h"
#include "motor.h"
#include "my1680.h"
#include "wifi.h"
#include "rtc.h"
#include "car.h"
int socks = 0;
extern int tcpflag;
int main(void)
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//�жϷ���
  SysTick_Config(72000);//ϵͳ�δ�ʱ����ʼ��
	Led_Config();//LED��ʼ��
	Key_Config();//������ʼ��
	Usart1_Config(115200);//����1��ʼ��
	Beep_Config();//��������ʼ��
	Rgb_Config();//RGB�����ʼ��
	Motor_Config(20000,72);//�������ʼ��
	My1680_Config();//MY1680��ʼ��
	TFTLCD_Init();//��Ļ��ʼ��
	LCD_ShowPicture(20,30,200,200,(uint8_t *)gImage_car);//��ʾͼƬ
	LCD_ShowStringAndHz(72,0,96,16,16,(u8*)"����������ѧ",0);//��ʾ����
	LCD_ShowStringAndHz(72,17,96,16,16,(u8*)"123456",0);//��ʾ����
	printf("����������ѧ\r\n");
	RTC_Config();//RTC��ʼ������
	socks = Wifi_Initialization(WIFI_NAME,WIFI_PASWD);//�����ȵ�
	if(socks==0)
	{
		Delay_ms(3000);
		LCD_Clear(WHITE);
		LCD_ShowStringAndHz(80,10,128,16,16,(u8*)"����ƣ�ͼ��",0);
	}
	u8 keyvalue = 0;
	//Play_42(66,1);//��һ�������ļ��кţ��ڶ��������������
	while(1)
  {
		
		Led_Flow();
		if(Wifi_Time>50)
		{
			if(tcpflag==1)
			{
				Wifi_Data_Parse();//���ݷ���
			}
			Wifi_Time = 0;
		}
		if(Publish_Time>5)
		{
			if(tcpflag==1)
			{
				DatatoBaFa();//�����ϱ�
			}
			Publish_Time = 0;
		}
		if(Rtc_Time>1000)
		{
		
			GetRtcTime();//��ʾʱ��
			Rtc_Time = 0;
		}
		
		
		
		
		
		if(Key_Time>10)
		{
			keyvalue=Get_Keyvalue();
			Key_Time = 0;
		}	
		if(Dht_Time>1000)
		{
			DHT11_GetValue();//��ȡ��ʪ������
			Dht_Time = 0;
		}
		
		if(keyvalue==1)
		{
			BEEP_ON;
			R_ON;
			LED4_ON;
			Motor_Start(900);//����������
		}else if(keyvalue==2)
		{
			BEEP_OFF;
			R_OFF;
			Motor_Stop();
		}
		
	}
}









