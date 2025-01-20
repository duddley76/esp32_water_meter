#ifndef FLOW_H
#define FLOW_H

#include <Arduino.h>

extern unsigned long lastAngleUpdateTime;
extern float flowRateGPM;
extern float totalVolumeGallons;
extern float angularSpeed;
extern unsigned long currentTime;

void calculateFlowRate();

#endif