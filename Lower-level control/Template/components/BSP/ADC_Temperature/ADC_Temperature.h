#ifndef __ADC_TEMPERATURE_H__
#define __ADC_TEMPERATURE_H__

#include <stdint.h>

void ADC1_Init(void);
uint16_t middleValueFilter(void);
uint16_t LAverageFilter(void);
uint16_t KalmanFilter(uint16_t inData);
uint16_t test_temp(void);
uint16_t middlevalue(uint16_t value);
uint16_t ADC1_GetValue(void);

#endif /*__ADC_TEMPERATURE_H__*/
