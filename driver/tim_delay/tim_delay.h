#ifndef __TIM_DELAY_H__
#define __TIM_DELAY_H__


#include <stdint.h>


void tim_delay_init(void);
void tim_delay_us(uint16_t us);
void tim_delay_ms(uint16_t ms);

#endif /* __TIM_DELAY_H__ */
