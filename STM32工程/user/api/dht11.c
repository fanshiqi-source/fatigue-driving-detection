#include "dht11.h"
#include "delay.h"
#include "stdio.h"
//DHT11初始化函数
void DHT11_Config(u8 mode)
{
	//1.开启G口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOG,ENABLE);
	//定义DHT11配置结构体
	GPIO_InitTypeDef Dht_Struct = {0};
	Dht_Struct.GPIO_Pin = GPIO_Pin_11;//11号引脚
	Dht_Struct.GPIO_Speed = GPIO_Speed_50MHz;//50MHz
	if(mode==1)//设置为通用推挽输出
		 Dht_Struct.GPIO_Mode = GPIO_Mode_Out_PP;
	else if(mode==0)//设置为浮空输入
		 Dht_Struct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	
	GPIO_Init(GPIOG,&Dht_Struct);

}

//获取温湿度函数
u8 DHT11_ReadData(uint16_t *tem,uint16_t *hum)
{
	u8 data[5] = {0,0,0,0,0};//用来存放采集的数据
	//1.设置为输出模式
	DHT11_Config(1);
	//拉低20ms
	DHT11_DATA_LOW;
	Delay_ms(20);
	DHT11_DATA_HIGH;//拉高释放总线
	//设置为输入模式
	DHT11_Config(0);
	while(DHT11_DATA_IN==1);//等待低电平的到来
	while(DHT11_DATA_IN==0);//等待高电平的到来
	//等待接收DHT11，40位数据
	uint8_t i = 0,j = 0;
	for(i = 0;i<5;i++)//数据个数
	{
		for(j = 0;j<8;j++)//控制每个数据的位数
		{
			while(DHT11_DATA_IN==1);//等待低电平到来
			while(DHT11_DATA_IN==0);//等待高电平到来
			Delay_us(30);
			data[i]<<=1;
			if(DHT11_DATA_IN==1)
				data[i]++;
		}
	}
//校验
	if(data[4]==(data[0]+data[1]+data[2]+data[3]))
	{
		*hum = data[0];
		*tem = data[2];
		return 1;
	}else
		return 0;
}

uint16_t temp1 = 0;//接收温度
uint16_t humi1 = 0;//接收湿度
void DHT11_GetValue(void)
{
	if(DHT11_ReadData(&temp1,&humi1) == 1)
	{
		printf("temp:%d\r\n",temp1);
		printf("humi:%d\r\n",humi1);
	}		
}










