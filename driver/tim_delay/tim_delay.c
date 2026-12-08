#include "stm32f4xx.h"
#include  <string.h>

static volatile uint64_t tim_tick_count;

void tim_delay_init(void)
{
	RCC_ClocksTypeDef RCC_ClocksFreq;
	RCC_GetClocksFreq(&RCC_ClocksFreq);
	uint8_t apb1_clkfreq_mhz= RCC_ClocksFreq.PCLK1_Frequency / 1000 / 1000 * 2;
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseStructInit(&TIM_TimeBaseInitStructure);
	TIM_TimeBaseInitStructure.TIM_ClockDivision  = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 1000 - 1;
	TIM_TimeBaseInitStructure.TIM_Prescaler = apb1_clkfreq_mhz - 1;
	
	TIM_Cmd(TIM6, ENABLE);
	TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
	
	NVIC_InitTypeDef NVIC_InitStructure;
	memset(&NVIC_InitStructure, 0, sizeof(NVIC_InitTypeDef));
	NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	
}

static uint64_t tick_count_now(void)
{
	uint64_t now, last_count;
	do
	{
		last_count = tim_tick_count;
		now = last_count + TIM_GetCounter(TIM6);
		
	} while (last_count != tim_tick_count);
	
	return now;
}

void tim_delay_us(uint16_t us)
{
	uint64_t now = tick_count_now();
	while (tick_count_now() - now < us);
}

void tim_delay_ms(uint16_t ms)
{
	uint64_t now = tick_count_now();
	while (tick_count_now() - now < ms * 1000);
}

void TIM6_DAC_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM6, TIM_IT_Update) == SET)
	{
		TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
		tim_tick_count += 1000;
	}
}
