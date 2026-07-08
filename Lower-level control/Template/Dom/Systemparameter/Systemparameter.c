#include "Systemparameter.h"

SystemParameterTypedef System;

void SystemParameter_Init(void)
{
    uint8_t i = 0;

    System.XYZ.FeedRateMultiply = 100;
    System.XYZ.RelativeMode = false;
    System.XYZ.IsAxisExist = false;
    System.XYZ.Stop = false;

    for(i = 0;i < 4;i++)
    {
        System.XYZ.TargetPosition[i] = 0.0;
        System.XYZ.CurrentPosition[i] = 0.0;
        System.XYZ.BeforeGoHomePosition[i] = 0.0;
        System.XYZ.AxisRelativeMode[i] = false;
    }

    for(i = 0;i < 3;i++)
    {
        System.XYZ.GoHomeAddLength[i] = 0.0;
    }

    System.XYZ.Offset[0] = 0.0;
    System.XYZ.Offset[1] = 0.0;
    System.XYZ.FeedRate = 0.0;
    System.XYZ.NextFeedRate = 0.0;
    System.SystemState = System_PlatformInit;
}
