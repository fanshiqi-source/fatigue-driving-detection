#include "rtc.h"
#include "bsp_lcd.h"
#include "stdio.h"
struct tm mytime={0};//初始化时间
struct tm nowtime;//获取当前时间
void NVIC_RTCConfig(void)
{
  NVIC_InitTypeDef NVIC_InitStructure={0};

  /* Configure one bit for preemption priority */
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);

  /* Enable the RTC Interrupt */
  NVIC_InitStructure.NVIC_IRQChannel = RTC_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

void RTC_Config(void)
{
	/* Enable PWR and BKP clocks */
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
  /* Allow access to BKP Domain */
  PWR_BackupAccessCmd(ENABLE);
  /* Enable LSE */
  RCC_LSEConfig(RCC_LSE_ON);
  /* Wait till LSE is ready */
  while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET)
  {}
  /* Select LSE as RTC Clock Source */
  RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
  /* Enable RTC Clock */
  RCC_RTCCLKCmd(ENABLE);

  /* Wait for RTC registers synchronization */
  RTC_WaitForSynchro();

  /* Wait until last write operation on RTC registers has finished */
  RTC_WaitForLastTask();

  /* Enable the RTC Second */
  RTC_ITConfig(RTC_IT_SEC, ENABLE);

  /* Wait until last write operation on RTC registers has finished */
  RTC_WaitForLastTask();

  /* Set RTC prescaler: set RTC period to 1sec */
  RTC_SetPrescaler(32767); /* RTC period = RTCCLK/RTC_PR = (32.768 KHz)/(32767+1) */

  /* Wait until last write operation on RTC registers has finished */
  RTC_WaitForLastTask();
	
//  NVIC_RTCConfig();//打开RTC 1s中断
}

/*调时间 -- 修改计数器的值*/
void Time_Adjust(void)
{
	u32 count = 0;
	/* Wait until last write operation on RTC registers has finished */
	RTC_WaitForLastTask();
	/* Change the current time */
	count = mktime(&mytime);//2023-10-28 10:43:00 -- 转化为秒数（从1900到现在的秒数）
	RTC_SetCounter(count);
	/* Wait until last write operation on RTC registers has finished */
	RTC_WaitForLastTask();
//	printf("Time_Adjust-----------\r\n");
}

/*
每秒钟中断1次，显示当前的时间
*/

void RTC_IRQHandler(void)
{
	u32 now_counter = 0;//保存当前计数器的值
	char buff[64]="\0";
  if(RTC_GetITStatus(RTC_IT_SEC) != RESET)
  {
    /* Clear the RTC Second interrupt */
    RTC_ClearITPendingBit(RTC_IT_SEC);
		
		now_counter = RTC_GetCounter();//获取RTC计数器中的值
		struct tm *ptime = localtime(&now_counter);
		
		sprintf(buff,"%d-%d-%d %2d:%2d:%2d",
									ptime->tm_year+1900,
									ptime->tm_mon+1,
									ptime->tm_mday,
		              ptime->tm_hour,ptime->tm_min,ptime->tm_sec);
	    LCD_ShowStringAndHz(60,300,150,16,16,(u8*)buff,0);
//		LCD_ShowString(0,160,(u8 *)buff,BLACK,WHITE,16,0);
    /* Wait until last write operation on RTC registers has finished */
    RTC_WaitForLastTask();
  }
}

//uint32_t total_sec = 0;
//void RTC_Set_AlarmTime(uint16_t year,
//							uint8_t mon,
//							uint8_t day,
//							uint8_t hour,
//							uint8_t min,
//							uint8_t sec)
//{
//	char buff[64]="\0";
//	//将传递的参数按照顺序放在结构体里边
////	struct tm date_time_info;
////	//年从1900开始
////	date_time_info.tm_year = year-1900;
////	//月从0-11   0代表1月
////	date_time_info.tm_mon = mon - 1;
////	date_time_info.tm_mday = day;
////	date_time_info.tm_hour = hour;
////	date_time_info.tm_min = min;
////	date_time_info.tm_sec = sec;
////	printf("RTC_Set_AlarmTime.........\r\n");
//	//将年月日，时分秒表示的时间转换为
//	//从1970年1月1日0时0分0秒距离该时间的秒数值
//	total_sec = mktime(&mytime);
//	
//	sprintf(buff,"%d-%d-%d %2d:%2d:%2d",
//									mytime.tm_year+1900,
//									mytime.tm_mon+1,
//									mytime.tm_mday,
//		              mytime.tm_hour,mytime.tm_min,mytime.tm_sec);
//	LCD_ShowStringAndHz(60,300,150,16,16,(u8*)buff,0);
//	
//	
//	
////	//开启PWR和备份域的时钟
////  RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
////	//允许访问备份域
////  PWR_BackupAccessCmd(ENABLE);
////	
////	//等待时钟同步  RTC的时钟和APB1的时钟
////  RTC_WaitForSynchro();
//	//等待上一个任务完成
//	RTC_WaitForLastTask();
////	//将获取的秒数值赋值给闹钟寄存器
////	RTC_SetAlarm(total_sec);	
////	//等待上一个任务完成
////	RTC_WaitForLastTask();
//}


//void RTC_Config(void)
//{

//	if(BKP_ReadBackupRegister(BKP_DR1) != 0xA6A6)
//	{
//		//RTC初始化过程
//		//1.使能电源和后备区域时钟和访问
//		RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
//		PWR_BackupAccessCmd(ENABLE);
//		BKP_DeInit();//BKP  RESET

//		//2.时钟源选择 LSE
//		RCC_LSEConfig(RCC_LSE_ON);//使能LSE
//		//		RCC_LSICmd(ENABLE);
//		while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET)
//		{}//等待LSE准备完毕
//		RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);//选择lse作为rtc时钟源
//		RCC_RTCCLKCmd(ENABLE);//使能RTC时钟
//		RTC_WaitForSynchro();//等待RTC同步
//		RTC_WaitForLastTask();//等待RTC操作完成

//		//3.时钟分频
//		RTC_SetPrescaler(39999); /* RTC period = RTCCLK/RTC_PR = (32.768 KHz)/(32767+1) */
//		RTC_WaitForLastTask();	
//		//4.RTC赋初值
//		//2025-07-29 14:44:33
//		RTC_SetCounter(1753771473);
//		RTC_WaitForLastTask();				
//		//5.中断(根据需求，可要可不要)  NVIC  中断服务函数
//		//    RTC_ITConfig(RTC_IT_SEC, ENABLE);
//		//    RTC_WaitForLastTask();

//		BKP_WriteBackupRegister(BKP_DR1, 0xA6A6);
//	}
//}

struct tm  SysTime = {0};
//struct tm *rtc = NULL;
void GetRtcTime(void)
{
	char buff[64]="\0";
	uint32_t sec = RTC_GetCounter();//获取当前RTC的计数值
	SysTime = *localtime(&sec);
	sprintf(buff,"%d-%d-%d %2d:%2d:%2d",
									SysTime.tm_year+1900,
									SysTime.tm_mon+1,
									SysTime.tm_mday,
		              SysTime.tm_hour,SysTime.tm_min,SysTime.tm_sec);
	LCD_ShowStringAndHz(60,300,150,16,16,(u8*)buff,0);
}
