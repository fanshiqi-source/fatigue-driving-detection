#include "beep.h"
//蜂鸣器初始化函数
void Beep_Config(void)
{
	//1.开启C口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);
	//2.定义蜂鸣器配置结构体
	GPIO_InitTypeDef Beep_Struct = {0};
	Beep_Struct.GPIO_Mode = GPIO_Mode_Out_PP;//通用推挽输出
	Beep_Struct.GPIO_Pin  =GPIO_Pin_0;//0号引脚
	Beep_Struct.GPIO_Speed = GPIO_Speed_50MHz;//50MHz
	GPIO_Init(GPIOC,&Beep_Struct);
	BEEP_OFF;
}
