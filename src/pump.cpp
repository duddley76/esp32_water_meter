#include "pump.h"
#include "config.h"

// Define variables (as declared in header file)
unsigned long lastPulseTime = 0;        // Timestamp of the last pump pulse
unsigned int pulseBuffer = 0;           // Buffer to store extra pulses
float pumpPulseInterval = 0.0;          // Calculated time between pulses
bool pumpState = false;                 // Current state of the pump (on/off)
unsigned long pumpOnTime = 0;           // Timestamp when the pump was turned on
long totalPumpPulses = 0;              // Total number of pump pulses sent

void sendPumpPulse() {
  digitalWrite(pumpControlPin, HIGH); // Turn on the pump
  pumpOnTime = millis(); // Record the time the pump was turned on
  pumpState = true; // Update the pump state
  totalPumpPulses++; // Increment the total pump pulses counter
}

void managePumpPulse() {
  if (pumpState == true && (millis() - pumpOnTime >= pulseDuration)) {
    digitalWrite(pumpControlPin, LOW); // Turn off the pump after the pulse duration
    pumpState = false; // Update the pump state
  }

  // Handle the pulse buffer
  if (pulseBuffer > 0 && (millis() - lastPulseTime >= (60000.0 / maxPumpRate)) && flowRateGPM == 0) {
    sendPumpPulse();
    pulseBuffer--;
    lastPulseTime = millis();
  }
}