#include "stm32f4xx.h"
#include "rtc.h"
#include <string.h>

void rtc_init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
	PWR_BackupAccessCmd(ENABLE);
	RCC_LSEConfig(RCC_LSE_ON);
	while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
	RCC_RTCCLKCmd(ENABLE);
	RTC_WaitForSynchro(); 
	RTC_InitTypeDef RTC_InitStructure;
	RTC_StructInit(&RTC_InitStructure);  
	RTC_Init(&RTC_InitStructure);       
	
	
}
static void _rtc_set_time_once(const rtc_date_time_t *time)
{

	RTC_DateTypeDef Date;
	RTC_TimeTypeDef Time;
	
	RTC_DateStructInit(&Date);
	RTC_TimeStructInit(&Time);
	
	Date.RTC_Year = time->year - 2000;
	Date.RTC_Month = time->month;
	Date.RTC_Date = time->day;
	Date.RTC_WeekDay = time->weekday;
	Time.RTC_Hours = time->hour;
	Time.RTC_Minutes = time->minute;
	Time.RTC_Seconds = time->second;
	
	RTC_SetDate(RTC_Format_BIN, &Date);
	RTC_SetTime(RTC_Format_BIN, &Time);
}

static void _rtc_get_time_once(rtc_date_time_t *time)
{
	RTC_DateTypeDef Date;
	RTC_TimeTypeDef Time;
	
	RTC_DateStructInit(&Date);
	RTC_TimeStructInit(&Time);
	
	RTC_GetDate(RTC_Format_BIN, &Date);		// 2026/3/10 23:59:59:9999
	RTC_GetTime(RTC_Format_BIN, &Time);		// 2026/3/11 00:00:00
	
	time->year = Date.RTC_Year + 2000;
	time->month = Date.RTC_Month;
	time->day = Date.RTC_Date;
	time->weekday = Date.RTC_WeekDay;
	time->hour = Time.RTC_Hours;
	time->minute = Time.RTC_Minutes;
	time->second = Time.RTC_Seconds;
}

//设置的时间和获取的时间要一致
void rtc_set_time(const rtc_date_time_t *time)
{
	rtc_date_time_t gtime;
	do{
		_rtc_get_time_once(&gtime);
		_rtc_set_time_once(time);
	} while(time->second != gtime.second);
}

//俩次获取到的时间要一致
void rtc_get_time(rtc_date_time_t *time)
{
	rtc_date_time_t time1;
	rtc_date_time_t time2;
	
	do{
		_rtc_get_time_once(&time1);
		_rtc_get_time_once(&time2);
	} while(memcmp(&time1, &time2, sizeof(rtc_date_time_t)) != 0);
	
	memcpy(time, &time1, sizeof(rtc_date_time_t));
}
