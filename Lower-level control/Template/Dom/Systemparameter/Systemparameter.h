#ifndef __SYSTEMPARAMETER_H__
#define __SYSTEMPARAMETER_H__

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    System_PlatformInit = 0,
    System_TemperatureInit,
    System_Work,
}SystemParameter_SyestemState;

typedef struct XYZPARAMETER_T
{
    double TargetPosition[4];
    double CurrentPosition[4];
    double BeforeGoHomePosition[4];

    double FeedRate;
    double NextFeedRate;
    uint32_t FeedRateMultiply;

    double Offset[2];
    double GoHomeAddLength[3];

    bool RelativeMode;
    bool AxisRelativeMode[4];
    bool IsAxisExist;
    bool Stop;
}XYZParameterTypedef;

typedef struct SYSTEMPARAMETER_T
{
    XYZParameterTypedef XYZ;
    SystemParameter_SyestemState SystemState;
}SystemParameterTypedef;

void SystemParameter_Init(void);

extern SystemParameterTypedef System;

#endif /*__SYSTEMPARAMETER_H__*/
