#ifndef ENCODER_H
#define ENCODER_H

#include <Arduino.h>
#include <Wire.h>
#include "AMS_AS5048B.h"

// Encoder Variables
extern AMS_AS5048B encoder;
extern float currentAngle;
extern float previousAngle;
extern float previousUnwrappedAngle;
extern int rotationCount;
extern long totalRotations;
extern float unwrappedAngle;

// Magnet Strength Monitoring
extern unsigned long lastMagnetCheckTime;
extern bool magnetPresent;
extern byte agcValue;
extern byte diagValue;

// Encoder Functions
float getRawEncoderReading();
void initializeEncoder();
void checkMagnetPresence();

#endif