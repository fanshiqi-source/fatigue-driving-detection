#ifndef __BEEP_H_
#define __BEEP_H_
#include "stm32f10x.h"
#define BEEP_OFF GPIO_ResetBits(GPIOC,GPIO_Pin_0)
#define BEEP_ON GPIO_SetBits(GPIOC,GPIO_Pin_0)

void Beep_Config(void);//Íâ²¿ÉùÃ÷
#endif
