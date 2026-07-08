#ifndef __GPTIMER_TEMPERATURE_H__
#define __GPTIMER_TEMPERATURE_H__

void Timer2_RegisterCallback(void (*Callback)(void));
void Timer2_Init(void);
void Timer2_Enable(void);
void Timer2_Disable(void);

#endif /*__GPTIMER_TEMPERATURE_H__*/
