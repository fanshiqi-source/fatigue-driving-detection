#include "motor.h"
/**
	*@brief 初始化PWM控制震动马达
	*@param arr：自动重装载值
	*@param psc: 预分频系数
	*@retval 无
**/
void Motor_Config(uint16_t arr,uint16_t psc)
{
	//开启B口时钟及使能AFIO外设时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB|RCC_APB2Periph_AFIO,ENABLE);
	//定义配置结构体
	GPIO_InitTypeDef Gpio_Struct = {0};
	Gpio_Struct.GPIO_Mode = GPIO_Mode_AF_PP;//复用推挽输出
	Gpio_Struct.GPIO_Pin =  GPIO_Pin_6;//6号引脚
	Gpio_Struct.GPIO_Speed = GPIO_Speed_50MHz;//50MHz
	//使配置有效
	GPIO_Init(GPIOB,&Gpio_Struct);
	//开启TIM4时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4,ENABLE);
	//定义TIM配置结构体
	TIM_TimeBaseInitTypeDef Tim_Struct = {0};
	Tim_Struct.TIM_Period = arr-1;//重装载
	Tim_Struct.TIM_Prescaler = psc-1;//预分频系数
	Tim_Struct.TIM_ClockDivision = TIM_CKD_DIV1;//设置时钟分频系数
	Tim_Struct.TIM_CounterMode = TIM_CounterMode_Up;//向上计数
	//使配置有效
	TIM_TimeBaseInit(TIM4,&Tim_Struct);
	//配置PWM波
	//定义PWM配置结构体
	TIM_OCInitTypeDef Pwm_Struct = {0};
	Pwm_Struct.TIM_OCMode = TIM_OCMode_PWM1;//PWM1模式
	Pwm_Struct.TIM_OutputState = TIM_OutputState_Enable;//使能输出
	Pwm_Struct.TIM_OCPolarity = TIM_OCPolarity_High;//高电平有效
	Pwm_Struct.TIM_Pulse = 0;//初始占空比为0
	//使配置有效
	TIM_OC1Init(TIM4,&Pwm_Struct);
	//极性使能
	TIM_OC1PreloadConfig(TIM4,TIM_OCPreload_Enable);
	//使能自动重装载
	TIM_ARRPreloadConfig(TIM4,ENABLE);
	//使能定时器
	TIM_Cmd(TIM4,ENABLE);
	//使能PWM波输出
	TIM_CtrlPWMOutputs(TIM4,ENABLE);
}



//设置马达占空比
void Motor_SetDuty(uint16_t duty)
{
	uint16_t arr = TIM4->ARR;//获取自动重装载值
	//限制占空比范围
	if(duty>1000)duty =1000;
	//计算比较直及设置
	uint16_t compare = (arr*duty)/1000;
	TIM4->CCR1 = compare;

}

//启动震动马达
void Motor_Start(uint16_t start)
{
	Motor_SetDuty(start);
}
//停止震动马达
void Motor_Stop(void)
{
	Motor_SetDuty(0);
}

