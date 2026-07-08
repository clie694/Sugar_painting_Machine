#ifndef __APPALICATION_H__
#define __APPALICATION_H__

#include "Init.h"
#include "Systemparameter.h"

void Appalication(void);
void ProcessCommand(void);

void GetCoordinate(void);
void PrepareMove(void);
void GetArcCoordinate(void);
void PrepareArcMove(bool ArcDir);
void SetCurPosition(double Position_X,double Position_Y,double Position_Z,double Position_E);
void SetSingleCurPosition(Axis SingleAxis,double Position);
void GoHome_RecheckStopper(Axis SingleAxis);
void SingleAxisGoHome(Axis SingleAxis);
void GoHome(void);
void G1002_Task(void);

void OtherTask(void);

#endif /*__APPALICATION_H__*/
