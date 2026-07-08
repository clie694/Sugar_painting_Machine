#ifndef __GPTIMER_MOTORPULSE_H__
#define __GPTIMER_MOTORPULSE_H__

void Timer1_RegisterCallback(void (*Callback)(void));
void Timer1_Init(void);
void Timer1_Enable(void);
void Timer1_Disable(void);

#endif /*__GPTIMER_MOTORPULSE_H__*/
