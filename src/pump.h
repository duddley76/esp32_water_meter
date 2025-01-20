#ifndef PUMP_H
#define PUMP_H

#include <Arduino.h>

extern unsigned long lastPulseTime;
extern unsigned int pulseBuffer;
extern float pumpPulseInterval;
extern bool pumpState;
extern unsigned long pumpOnTime;
extern long totalPumpPulses;

void sendPumpPulse();
void managePumpPulse();

#endif