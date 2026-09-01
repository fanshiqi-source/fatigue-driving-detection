#ifndef __LED_H_
#define __LED_H_

#include "stm32f10x.h"
#define LED1_OFF GPIO_SetBits(GPIOE,GPIO_Pin_2)
#define LED1_ON GPIO_ResetBits(GPIOE,GPIO_Pin_2)
#define LED2_OFF GPIO_SetBits(GPIOE,GPIO_Pin_3)
#define LED2_ON GPIO_ResetBits(GPIOE,GPIO_Pin_3)
#define LED3_OFF GPIO_SetBits(GPIOE,GPIO_Pin_4)
#define LED3_ON GPIO_ResetBits(GPIOE,GPIO_Pin_4)
#define LED4_OFF GPIO_SetBits(GPIOE,GPIO_Pin_5)
#define LED4_ON GPIO_ResetBits(GPIOE,GPIO_Pin_5)
void Led_Config(void);//外部声明
void Led_Flow(void);//外部声明
void Led_Breath(void);//外部声明

#endif
