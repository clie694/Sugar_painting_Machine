#ifndef __INIT_H_
#define __INIT_H_

/*BSP*/
#include "UART_Test.h"
#include "GPTimer_SystemTick.h"
#include "ADC_Temperature.h"

/*MARLIN*/
#include "Stopper.h"
#include "GCode.h"
#include "Stepper.h"
#include "Planner.h"
#include "Motor.h"
#include "Temperature.h"

/*DOM*/
#include "ExtendTimer.h"
#include "Configuration.h"
#include "Systemparameter.h"

void Init(void);

extern ExtendTimer_FlagTypedef ExtendFlag;
extern GCodeBufferTypedef GCodeResolverStructure;
extern StepperTypedef StepperStructure;
extern TemperatureTypedef Temperature;

extern ExtendTimer_TaskTypedef ExtendTimer_Task3000ms;

#endif /*__INIT_H_*/
