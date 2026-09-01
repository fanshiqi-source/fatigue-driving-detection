#include "usart1.h"
#include "stdio.h"
uint8_t data = 0;
//串口初始化函数
void Usart1_Config(uint32_t brr)
{
	//开始时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	//定义Gpio口配置结构体
	GPIO_InitTypeDef Gpio_Strcut = {0};
	//A9--TX 
	Gpio_Strcut.GPIO_Mode = GPIO_Mode_AF_PP;//复用推挽输出
	Gpio_Strcut.GPIO_Pin = GPIO_Pin_9;//9号引脚
	Gpio_Strcut.GPIO_Speed = GPIO_Speed_50MHz;//50MHz
	GPIO_Init(GPIOA,&Gpio_Strcut);
	//A10--RX
	Gpio_Strcut.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
	Gpio_Strcut.GPIO_Pin = GPIO_Pin_10;//10号引脚
	GPIO_Init(GPIOA,&Gpio_Strcut);
	//USART1时钟开启
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	//定义usart1配置结构体
	USART_InitTypeDef Usart_Struct = {0};
	Usart_Struct.USART_BaudRate = brr;//设置波特率
	Usart_Struct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//不使用硬件流控制
	Usart_Struct.USART_Mode = USART_Mode_Rx|USART_Mode_Tx;//收发模式
	Usart_Struct.USART_Parity = USART_Parity_No;//无校验
	Usart_Struct.USART_StopBits = USART_StopBits_1;//1位停止位
	Usart_Struct.USART_WordLength = USART_WordLength_8b;//8位数据位
	//使配置生效
	USART_Init(USART1,&Usart_Struct);
	//使能串口
	USART_Cmd(USART1,ENABLE);
	//开启接收中断
	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);
	//开启空闲中断
	USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
	//中断配置
	//定义中断结构体
	NVIC_InitTypeDef Nvic_Struct = {0};
	Nvic_Struct.NVIC_IRQChannel = USART1_IRQn;//串口1通道
	Nvic_Struct.NVIC_IRQChannelCmd = ENABLE;//使能
	Nvic_Struct.NVIC_IRQChannelPreemptionPriority = 0;//主优先级
	Nvic_Struct.NVIC_IRQChannelSubPriority = 1;//次优先级
	//使配置生效
	NVIC_Init(&Nvic_Struct);
}

//中断服务函数
void USART1_IRQHandler(void)
{
	if(USART_GetFlagStatus(USART1,USART_FLAG_RXNE)==SET)
	{
			//清标志位
			USART_ClearFlag(USART1,USART_FLAG_RXNE);
			data = USART_ReceiveData(USART1);
	}
	if(USART_GetFlagStatus(USART1,USART_FLAG_IDLE)==SET)
	{
			USART1->DR;
			USART1->SR;
	}
}
//重定向函数
int fputc(int ch,FILE *fp)
{
	while(USART_GetFlagStatus(USART1,USART_FLAG_TC)==RESET);
	USART_SendData(USART1,ch);
	return ch;
}



