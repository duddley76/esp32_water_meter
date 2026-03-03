#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <WiFiClient.h>
#include <EEPROM.h>
#include "SPIFFS.h"
#include "config.h"        // Define your configuration constants here
#include "encoder.h"
#include "flow.h"
#include "pump.h"
#include "webserver.h"
#include "wifi.h"

void setup() {
  Serial.begin(9600);

  // Initialize encoder
  initializeEncoder();

  // Connect to Wi-Fi
  setupWiFi();

  // Initialize OTA
  ArduinoOTA.begin();

  // Initialize Telnet server
  telnetServer.begin();
  Serial.println("Telnet server started");

  // Initialize Pump Control Pin
  pinMode(pumpControlPin, OUTPUT);
  digitalWrite(pumpControlPin, LOW); // Ensure pump is initially off

  // Initialize EEPROM
  EEPROM.begin(EEPROM_SIZE); // Initialize EEPROM (adjust size if needed)

  // Read pumpPulsesPerGallon from EEPROM
  float storedValue;
  EEPROM.get(0, storedValue);

  // Check for valid stored value (not NaN or out of a reasonable range)
  if (!isnan(storedValue) && storedValue > 0 && storedValue < 1000) {
    pumpPulsesPerGallon = storedValue;
  } else {
    pumpPulsesPerGallon = DEFAULT_PUMP_PULSES_PER_GALLON; // Default value
  }

  // Initialize SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("An Error has occurred mounting SPIFFS");
    return;
  }

  // Set up web server
  setupWebServer();
}

void loop() {
  ArduinoOTA.handle(); // Handle OTA updates

  // Update Encoder Readings
  encoder.updateMovingAvgExp();

  // Check for magnet presence periodically
  if (millis() - lastMagnetCheckTime >= magnetCheckInterval) {
    lastMagnetCheckTime = millis();
    checkMagnetPresence();
  }

  // Handle based on magnet presence
  if (magnetPresent) {
    // Normal operation

    // Read the current raw angle from the encoder
    currentAngle = getRawEncoderReading();

    // Rollover Detection and Correction
    float angleDifference = currentAngle - previousAngle;

    // Adjust for rollover
    if (angleDifference > 180.0) {
      rotationCount--;
      totalRotations--;
    } else if (angleDifference < -180.0) {
      rotationCount++;
      totalRotations++;
    }

    // Calculate the unwrapped angle
    unwrappedAngle = currentAngle + (rotationCount * 360.0);

    // Check if the angle has changed significantly
    if (abs(unwrappedAngle - previousUnwrappedAngle) >= angleChangeThreshold) {
      // Update previousUnwrappedAngle ONLY if the change is significant
      previousUnwrappedAngle = unwrappedAngle;

      // Update time
      lastAngleUpdateTime = currentTime;

      // Calculate flow rate and total volume
      calculateFlowRate();

      // Print both currentAngle and unwrappedAngle on the same line
      Serial.print("CurAng:");
      Serial.print(currentAngle);
      Serial.print(", UnwAng:");
      Serial.print(unwrappedAngle);
      Serial.print(", TotRots:");
      Serial.print(totalRotations);
      Serial.print(", Flow:");
      Serial.println(flowRateGPM);

      // Update previous angle for the next iteration
      previousAngle = currentAngle;
    }
  } else {
    // Magnet lost - take appropriate action
    flowRateGPM = 0; // Stop flow calculations
    // You might want to add other actions here, like:
    // - Stopping the pump completely 
    // - Displaying an error message on the HMI
    // - Sending an alert
  }

  // Manage Pump Pulse
  managePumpPulse();

  // Update ESP32 stats periodically
  static unsigned long lastStatsUpdateTime = 0;
  if (millis() - lastStatsUpdateTime > 1000) {
    lastStatsUpdateTime = millis();

    // Get CPU usage (approximate)
    cpuUsage = 100.0 - (float)xPortGetIdleTaskHandle() / (float)xTaskGetTickCount() * 100.0;

    // Get uptime
    uptime = getUptime();
  }
}