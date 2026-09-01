#ifndef __MOTOR_H_
#define __MOTOR_H_
#include "stm32f10x.h"
void Motor_Config(uint16_t arr,uint16_t psc);//外部声明
void Motor_Start(uint16_t start);//外部声明
void Motor_Stop(void);//外部声明
#endif
