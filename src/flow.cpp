#include "flow.h"
#include "config.h"
#include "encoder.h"
#include "pump.h"

// Define variables (as declared in header file)
unsigned long lastAngleUpdateTime = 0;
float flowRateGPM = 0.0;
float totalVolumeGallons = 0.0;
float angularSpeed = 0.0;
unsigned long currentTime = 0;

void calculateFlowRate() {
  // Calculate the angular speed (degrees per second)
  currentTime = millis();

  // Calculate time difference
  unsigned long timeDifference = currentTime - lastAngleUpdateTime;

  // Calculate angular speed using current and previous angles
  if (rotationCount == 0 || rotationCount == totalRotations) {
    angularSpeed = (currentAngle - previousAngle) / timeDifference * 1000.0;
  } else if (rotationCount == 1) {
    angularSpeed = ((currentAngle + 360) - previousAngle) / timeDifference * 1000.0;
  } else if (rotationCount == -1) {
    angularSpeed = ((currentAngle) - (previousAngle + 360)) / timeDifference * 1000.0;
  }

  // Convert angular speed to flow rate
  flowRateGPM = abs(angularSpeed) * (GALLONS_PER_REVOLUTION / 360.0) * 60.0; //using absolute value to eliminate negative flow rates from negative angular speeds

  // Calculate the required pump pulse interval based on flow rate and pulses per gallon
  if (flowRateGPM > 0) {
    pumpPulseInterval = 60000.0 / (flowRateGPM * pumpPulsesPerGallon); // Milliseconds per pulse
  } else {
    pumpPulseInterval = 0; // No pulses when flow is zero
  }

  // Manage Pump Pulses
  if (flowRateGPM > 0) {
    if (millis() - lastPulseTime >= pumpPulseInterval) {
      if ((60.0 / pumpPulseInterval) <= maxPumpRate) {
        // Pump is capable of handling the required rate, send a pulse
        sendPumpPulse();
        lastPulseTime = millis();
      } else {
        // Flow rate too high, add to buffer
        pulseBuffer++;
      }
    }
  }

  // Calculate total volume (convert from gallons/minute * milliseconds to gallons)
  totalVolumeGallons += flowRateGPM * timeDifference / 60000.0;
}