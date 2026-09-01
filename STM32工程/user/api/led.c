#include "led.h"
#include "delay.h"
//LED初始化函数
void Led_Config(void)
{
	//1.开启E口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE,ENABLE);
	//定义LED配置结构体
	GPIO_InitTypeDef Led_Struct = {0};
	Led_Struct.GPIO_Mode = GPIO_Mode_Out_PP;//通用推挽输出
	Led_Struct.GPIO_Pin = GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5;//2号引脚
	Led_Struct.GPIO_Speed = GPIO_Speed_50MHz;//50MHz
	//使配置有效
	GPIO_Init(GPIOE,&Led_Struct);
	//默认关灯
	LED1_OFF;
	LED2_OFF;
	LED3_OFF;
	LED4_OFF;
}

//流水灯
void Led_Flow(void)
{
	static uint8_t num = 0;
	if(Led_Time>200)
	{
		switch(num)
		{
			case 0:LED1_ON;LED2_OFF;LED3_OFF;  break;
			case 1:LED1_OFF;LED2_ON;LED3_OFF; break;
			case 2:LED1_OFF;LED2_OFF;LED3_ON; break;
			default: break;
		}
		num++;
		num%=3;
		Led_Time = 0;
	}	
}

void Led_Breath(void)
{
	for(uint16_t i = 0;i<1000;i++)
	{
		LED4_ON;
		Delay_us(i);
		LED4_OFF;
		Delay_us(1000-i);
	}
	for(uint16_t i = 0;i<1000;i++)
	{
		LED4_OFF;
		Delay_us(i);
		LED4_ON;
		Delay_us(1000-i);
	}
}


