#ifndef __GPIO_STOPPER_H__
#define __GPIO_STOPPER_H__

#include <stdint.h>

void StopperGPIO_XInit(void);
void StopperGPIO_YInit(void);
void StopperGPIO_ZInit(void);

uint8_t StopperGPIO_XMinGetState(void);
uint8_t StopperGPIO_XMaxGetState(void);
uint8_t StopperGPIO_YMinGetState(void);
uint8_t StopperGPIO_YMaxGetState(void);
uint8_t StopperGPIO_ZMinGetState(void);

#endif /*__GPIO_STOPPER_H__*/
