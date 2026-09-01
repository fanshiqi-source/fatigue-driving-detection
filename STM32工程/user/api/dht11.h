#ifndef __DHT11_H_
#define __DHT11_H_
#include "stm32f10x.h"
#define DHT11_DATA_HIGH GPIO_SetBits(GPIOG,GPIO_Pin_11)
#define DHT11_DATA_LOW GPIO_ResetBits(GPIOG,GPIO_Pin_11)
#define DHT11_DATA_IN GPIO_ReadInputDataBit(GPIOG,GPIO_Pin_11)

extern uint16_t temp1;
extern uint16_t humi1;

void DHT11_GetValue(void);//Íâ²¿ÉùÃ÷

#endif
