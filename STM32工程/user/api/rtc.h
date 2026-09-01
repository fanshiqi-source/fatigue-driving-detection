#ifndef _RTC_H_
#define _RTC_H_

#include "stm32f10x.h"
#include "time.h"
//#include "stm32f10x_rtc.h"
extern struct tm mytime;
void RTC_Config(void);
void Time_Adjust(void);
void RTC_Set_AlarmTime(uint16_t year,
							uint8_t mon,
							uint8_t day,
							uint8_t hour,
							uint8_t min,
							uint8_t sec);
void GetRtcTime(void);
#endif
