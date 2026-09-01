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
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);          // 中断分组
  SysTick_Config(72000);                                    // 系统滴答定时器 1ms
  Led_Config();                                             // LED流水灯初始化
  Key_Config();                                             // 按键初始化
  Usart1_Config(115200);                                    // 调试串口1（115200波特率）
  Beep_Config();                                            // 蜂鸣器初始化
  Rgb_Config();                                             // RGB LED初始化
  Motor_Config(20000, 72);                                  // 电机PWM初始化（20KHz）
  My1680_Config();                                          // 语音模块初始化（UART4）
  TFTLCD_Init();                                            // TFT-LCD初始化（FSMC接口）
  LCD_ShowPicture(20, 30, 200, 200, (uint8_t *)gImage_car); // 开机logo
  LCD_ShowStringAndHz(72, 0,  96, 16, 16, (u8*)"Fatigue Drive", 0);
  LCD_ShowStringAndHz(72, 17, 96, 16, 16, (u8*)"Monitor", 0);
  printf("Fatigue Monitor System boot ok\r\n");
  RTC_Config();                                             // RTC实时时钟初始化
  socks = Wifi_Initialization(WIFI_NAME, WIFI_PASWD);       // ESP8266 WiFi + TCP连服务器

  if(socks == 0)
  {
    Delay_ms(3000);
    LCD_Clear(WHITE);
    LCD_ShowStringAndHz(80, 10, 128, 16, 16, (u8*)"System Ready", 0);
  }

  u8 keyvalue = 0;

  while(1)
  {
    Led_Flow();                                             // LED流水灯（周期指示灯）

    if(Wifi_Time > 50)                                      // 50ms: 解析TCP下发指令
    {
      if(tcpflag == 1) { Wifi_Data_Parse(); }
      Wifi_Time = 0;
    }

    if(Publish_Time > 5)                                    // 5s: 上报一次状态到巴法云
    {
      if(tcpflag == 1) { DatatoBaFa(); }
      Publish_Time = 0;
    }

    if(Rtc_Time > 1000)                                     // 1s: 刷新LCD时间显示
    {
      GetRtcTime();
      Rtc_Time = 0;
    }

    if(Key_Time > 10)                                       // 10ms: 按键扫描
    {
      keyvalue = Get_Keyvalue();
      Key_Time = 0;
    }

    if(Dht_Time > 1000)                                     // 1s: DHT11温湿度采样
    {
      DHT11_GetValue();
      Dht_Time = 0;
    }

    // 按键1（测试用）手动触发报警
    if(keyvalue == 1)
    {
      BEEP_ON;
      R_ON;
      LED4_ON;
      Motor_Start(900);
    }
    // 按键2（测试用）解除报警
    else if(keyvalue == 2)
    {
      BEEP_OFF;
      R_OFF;
      Motor_Stop();
    }
  }
}
