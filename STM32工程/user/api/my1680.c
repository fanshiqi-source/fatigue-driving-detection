#include "my1680.h"
#include "string.h"
#include "stdio.h"

//初始化函数
void My1680_Config(void)
{
	//开时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);
	//PC10--TX 
	//定义配置结构体：
	GPIO_InitTypeDef Gpio_Struct = {0};
	Gpio_Struct.GPIO_Mode = GPIO_Mode_AF_PP;//复用推挽输出
	Gpio_Struct.GPIO_Pin = GPIO_Pin_10;//10号引脚
	Gpio_Struct.GPIO_Speed = GPIO_Speed_50MHz;//速度50MHz
	GPIO_Init(GPIOC,&Gpio_Struct);
	//PC11--RX 
	Gpio_Struct.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
	Gpio_Struct.GPIO_Pin = GPIO_Pin_11;//11号引脚
	GPIO_Init(GPIOC,&Gpio_Struct);
	//串口配置
	//打开UART4时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4,ENABLE);
	//定义配置结构体
	USART_InitTypeDef Usart_Struct = {0};
	Usart_Struct.USART_BaudRate = 9600;//设置波特率9600
	Usart_Struct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//不使用硬件流
	Usart_Struct.USART_Mode = USART_Mode_Rx|USART_Mode_Tx;//收发模式
	Usart_Struct.USART_Parity = USART_Parity_No;//无校验
	Usart_Struct.USART_StopBits = USART_StopBits_1;//1位停止位
	Usart_Struct.USART_WordLength = USART_WordLength_8b;//数据长度8
	USART_Init(UART4,&Usart_Struct);
	//使能UART4
	USART_Cmd(UART4,ENABLE);
}
//发送字节

void Usart4_SendData(u8 data)
{
	while(USART_GetFlagStatus(UART4,USART_FLAG_TC)==RESET);//等待上一次数据发送完成
	USART_SendData(UART4,data);//发送数据
}
//设置音量
void My1680_SetVol(u8 v)
{
	if(v>30)
	{
		v = 30;
	}
	Usart4_SendData(0x7E);
	Usart4_SendData(0x04);
	Usart4_SendData(0x31);
	Usart4_SendData(v);
	u8 cheak = (0x04^0x31^v);//计算校验码
	Usart4_SendData(cheak);
	Usart4_SendData(0xEF);
}

void Play_41(u8 H,u8 L)
{
	Usart4_SendData(0x7E);
	Usart4_SendData(0x05);
	Usart4_SendData(0x41);
	Usart4_SendData(H);
	Usart4_SendData(L);
	u8 cheak = (0x05^0x41^H^L);//计算出校验码
	Usart4_SendData(cheak);
	Usart4_SendData(0xEF);
}

void Play_42(u8 H,u8 L)
{
	Usart4_SendData(0x7E);
	Usart4_SendData(0x05);
	Usart4_SendData(0x42);
	Usart4_SendData(H);
	Usart4_SendData(L);
	u8 cheak = (0x05^0x42^H^L);//计算出校验码
	Usart4_SendData(cheak);
	Usart4_SendData(0xEF);
}






