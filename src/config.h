#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h> // Add this line to include Arduino definitions

// Water meter constants
#define GALLONS_PER_REVOLUTION 0.1  // 0.1 gallons for every full rotation

// Unit consts
#define U_DEG 3

// Add a threshold for angle change
const float angleChangeThreshold = 2.0; // Degrees

// Metering Pump Control
const int pumpControlPin = 26;         // GPIO pin connected to the NPN transistor base
const unsigned long pulseDuration = 50;  // Pulse duration in milliseconds
const unsigned long maxPumpRate = 125;  // Maximum pump rate in pulses per minute (PPM)
const float DEFAULT_PUMP_PULSES_PER_GALLON = 10; // Default pump pulses per gallon
float pumpPulsesPerGallon = DEFAULT_PUMP_PULSES_PER_GALLON;        // Pump pulses per gallon (adjustable)

// Magnet Strength Monitoring
const unsigned long magnetCheckInterval = 100; // Check every 100ms
const byte agcThreshold = 200;              // Threshold for detecting weak/lost magnet (adjust as needed)

// EEPROM size
const int EEPROM_SIZE = 512;

// EEPROM Storage
#define SSID_START_ADDRESS 0
#define SSID_LENGTH 32 // Maximum length of SSID
#define PASSWORD_START_ADDRESS (SSID_START_ADDRESS + SSID_LENGTH)
#define PASSWORD_LENGTH 64 // Maximum length of password

#endif