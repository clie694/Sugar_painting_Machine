#ifndef __GPTIMER_MOTORMANAGE_H__
#define __GPTIMER_MOTORMANAGE_H__

#include <stdint.h>

void BasicTimer7_RegisterCallback(void (*Callback)(void));
void BasicTimer7_Init(void);
void BasicTimer7_Enable(void);
void BasicTimer7_Disable(void);
void BasicTimer7_SetPeriodUS(uint32_t PeriodUS);

#endif /*__GPTIMER_MOTORMANAGE_H__*/
