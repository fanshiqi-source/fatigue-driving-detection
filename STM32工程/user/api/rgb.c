#include "rgb.h"
//RGB灯珠初始化
void Rgb_Config(void)
{
	//开启A口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	//定义RGB配置结构体
	GPIO_InitTypeDef Rgb_Struct = {0};
	Rgb_Struct.GPIO_Mode = GPIO_Mode_Out_PP;//通用推挽输出
	Rgb_Struct.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8;//6、7、8引脚
	Rgb_Struct.GPIO_Speed = GPIO_Speed_50MHz;//50MHz
	GPIO_Init(GPIOA,&Rgb_Struct);
	R_OFF;
	B_OFF;
	G_OFF;
}
