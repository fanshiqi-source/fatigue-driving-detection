#include "key.h"
//按键初始化
void Key_Config(void)
{
	//1.开启A和C的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOC,ENABLE);
	//定义按键配置结构体
	GPIO_InitTypeDef Key_Struct = {0};
	Key_Struct.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
	Key_Struct.GPIO_Pin = GPIO_Pin_0;//0号引脚
	//使配置生效
	GPIO_Init(GPIOA,&Key_Struct);
	//KEY2
	Key_Struct.GPIO_Pin = GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6;
	GPIO_Init(GPIOC,&Key_Struct);

}

u8 Get_Keyvalue(void)
{
	static uint32_t count1 = 0;
	static uint32_t count2 = 0;
	static uint32_t count3 = 0;
	static uint32_t count4 = 0;
	if(KEY1==1)
	{
		count1++;
	}
	else
	{
		if(count1>50)
		{
			count1=0;
			return 2;
		}else if(count1>2)
		{
			count1 = 0;
			return 1;
		}else
		{
			count1=0;
		}
	}
	//KEY2
	if(KEY2==0)
	{
		count2++;
	}
	else
	{
		if(count2>50)
		{
			count2=0;
			return 4;
		}else if(count2>2)
		{
			count2 = 0;
			return 3;
		}else
		{
			count2=0;
		}
	}
	//KEY3
	if(KEY3==0)
	{
		count3++;
	}
	else
	{
		if(count3>50)
		{
			count3=0;
			return 6;
		}else if(count3>2)
		{
			count3 = 0;
			return 5;
		}else
		{
			count3=0;
		}
	}
	//KEY4
	if(KEY4==0)
	{
		count4++;
	}
	else
	{
		if(count4>50)
		{
			count4=0;
			return 8;
		}else if(count4>2)
		{
			count4 = 0;
			return 7;
		}else
		{
			count4=0;
		}
	}
	return 0;
}

