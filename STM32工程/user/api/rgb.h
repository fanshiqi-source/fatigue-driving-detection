#ifndef __RGB_H_
#define __RGB_H_
#include "stm32f10x.h"
#define R_OFF GPIO_SetBits(GPIOA,GPIO_Pin_8)
#define R_ON GPIO_ResetBits(GPIOA,GPIO_Pin_8)
#define G_OFF GPIO_SetBits(GPIOA,GPIO_Pin_7)
#define G_ON GPIO_ResetBits(GPIOA,GPIO_Pin_7)
#define B_OFF GPIO_SetBits(GPIOA,GPIO_Pin_6)
#define B_ON GPIO_ResetBits(GPIOA,GPIO_Pin_6)
void Rgb_Config(void);//Íâ²¿ÉùÃ÷

#endif
