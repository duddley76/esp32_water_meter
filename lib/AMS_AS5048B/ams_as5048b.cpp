#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <ams_as5048b.h>
#include <ArduinoOTA.h>
#include <WiFiClient.h>
#include <EEPROM.h>
#include "SPIFFS.h"

// Pin definitions
#define SDA_PIN 21  // I2C SDA pin
#define SCL_PIN 22  // I2C SCL pin

// Water meter constants
#define GALLONS_PER_REVOLUTION 0.1  // 0.1 gallons for every full rotation

// Unit consts
#define U_DEG 3

// Add a threshold for angle change
const float angleChangeThreshold = 2.0; // Degrees

// Variables
AMS_AS5048B encoder;
float currentAngle = 0.0;           // Current raw angle from the encoder
float previousAngle = 0.0;          // Previous raw angle from the encoder
float previousUnwrappedAngle = 0.0; // Store the previous unwrapped angle
unsigned long lastAngleUpdateTime = 0;
float flowRateGPM = 0.0;
float totalVolumeGallons = 0.0;
float angularSpeed = 0.0;
AsyncWebServer server(80);
unsigned long currentTime = 0;
WiFiServer telnetServer(23);        // Create Telnet server on port 23
WiFiClient telnetClient;            // Telnet client object
int rotationCount = 0;              // Counter for full rotations within 0-360 range
long totalRotations = 0;            // Track total rotations (long for extended range)
float unwrappedAngle = 0.0;         // Total angle including rollovers (float for 0-360 range)

// Metering Pump Control
const int pumpControlPin = 26;         // GPIO pin connected to the NPN transistor base
const unsigned long pulseDuration = 50;  // Pulse duration in milliseconds
const unsigned long maxPumpRate = 125;  // Maximum pump rate in pulses per minute (PPM)
float pumpPulsesPerGallon = 10;        // Pump pulses per gallon (adjustable)
unsigned long lastPulseTime = 0;        // Timestamp of the last pump pulse
unsigned int pulseBuffer = 0;           // Buffer to store extra pulses
float pumpPulseInterval = 0.0;          // Calculated time between pulses
bool pumpState = false;                 // Current state of the pump (on/off)
unsigned long pumpOnTime = 0;           // Timestamp when the pump was turned on
long totalPumpPulses = 0;              // Total number of pump pulses sent

// Magnet Strength Monitoring
unsigned long lastMagnetCheckTime = 0;
const unsigned long magnetCheckInterval = 100; // Check every 100ms
bool magnetPresent = true;                  // Assume magnet is present initially
byte agcValue = 0;                          // Variable to store the AGC value
byte diagValue = 0;
const byte agcThreshold = 200;              // Threshold for detecting weak/lost magnet (adjust as needed)

// Wi-Fi credentials
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

float cpuUsage = 0.0;  // Add this line to declare cpuUsage globally
String uptime = "";    // Add this line to declare uptime globally

// Function to format bytes as human-readable size
String formatBytes(size_t bytes) {
  if (bytes < 1024) {
    return String(bytes) + " B";
  } else if (bytes < (1024 * 1024)) {
    return String(bytes / 1024.0) + " KB";
  } else if (bytes < (1024 * 1024 * 1024)) {
    return String(bytes / 1024.0 / 1024.0) + " MB";
  } else {
    return String(bytes / 1024.0 / 1024.0 / 1024.0) + " GB";
  }
}

// Function to get ESP32 uptime in seconds
String getUptime() {
  unsigned long uptimeMillis = millis();
  unsigned long uptimeSeconds = uptimeMillis / 1000;
  unsigned long days = uptimeSeconds / (24 * 3600);
  unsigned long hours = (uptimeSeconds % (24 * 3600)) / 3600;
  unsigned long minutes = (uptimeSeconds % 3600) / 60;
  unsigned long seconds = uptimeSeconds % 60;

  String uptimeString = "";
  if (days > 0) {
    uptimeString += String(days) + (days == 1 ? " day, " : " days, ");
  }
  if (hours > 0) {
    uptimeString += String(hours) + (hours == 1 ? " hour, " : " hours, ");
  }
  if (minutes > 0) {
    uptimeString += String(minutes) + (minutes == 1 ? " minute, " : " minutes, ");
  }
  uptimeString += String(seconds) + (seconds == 1 ? " second" : " seconds");

  return uptimeString;
}

void checkMagnetPresence() {
  // Read the AGC register (address 0xFA)
  agcValue = encoder.readRegister(0xFA);

  // Read the diagnostic register (address 0xFB)
  diagValue = encoder.readRegister(0xFB);

  // Check for AGC threshold and diagnostic flags
  if (agcValue > agcThreshold || (diagValue & 0x30) > 0) { // Check bits 4 and 5 (MAGL and MAGH)
    if (magnetPresent) { // Only print the message if magnetPresent was previously true
      magnetPresent = false; // Indicate potential magnet loss
      Serial.print("Warning: Possible magnet loss detected! AGC Value: ");
      Serial.print(agcValue);
      Serial.print(", DIAG Value: ");
      Serial.println(diagValue, BIN);
    }
  } else {
    magnetPresent = true; // Magnet is likely present
  }
}

void setup() {
  Serial.begin(9600);

  // Initialize AS5048B encoder
  encoder.begin();

  // Connect to Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }

  // Print ESP32 Local IP Address
  Serial.println(WiFi.localIP());

  // Initialize OTA
  ArduinoOTA.begin();

  // Start Telnet server
  telnetServer.begin();
  Serial.println("Telnet server started");

  // Web Server Root URL
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(SPIFFS, "/index.html", "text/html");
  });

  // Route for getting sensor data
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request) {
    String json = "{";
    json += "\"flowRateGPM\":" + String(flowRateGPM);
    json += ",\"totalVolumeGallons\":" + String(totalVolumeGallons);
    json += ",\"pumpPulsesPerGallon\":" + String(pumpPulsesPerGallon);
    json += ",\"pulseBuffer\":" + String(pulseBuffer);
    json += ",\"totalPumpPulses\":" + String(totalPumpPulses);
    json += ",\"magnetPresent\":" + String(magnetPresent);
    json += ",\"agcValue\":" + String(agcValue);
    json += ",\"wifiStatus\":\"" + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "\"";
    json += ",\"storageStatus\":\"" + String(formatBytes(SPIFFS.usedBytes())) + "/" + String(formatBytes(SPIFFS.totalBytes())) + "\"";
    json += ",\"cpuUsage\":\"" + String(cpuUsage) + "%\"";
    json += ",\"uptime\":\"" + uptime + "\"";
    json += "}";
    request->send(200, "application/json", json);
  });

  // Route for updating pump pulses per gallon
  server.on("/updatePumpPulsesPerGallon", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("value")) {
      pumpPulsesPerGallon = request->getParam("value")->value().toFloat();

      // Store in EEPROM
      EEPROM.put(0, pumpPulsesPerGallon);
      EEPROM.commit();

      request->send(200, "text/plain", "OK");
    } else {
      request->send(400, "text/plain", "Invalid Request");
    }
  });

  // Start server
  server.begin();

  // Initialize Pump Control Pin
  pinMode(pumpControlPin, OUTPUT);
  digitalWrite(pumpControlPin, LOW); // Ensure pump is initially off

  // Initialize EEPROM
  EEPROM.begin(512); // Initialize EEPROM (adjust size if needed)

  // Read pumpPulsesPerGallon from EEPROM
  float storedValue;
  EEPROM.get(0, storedValue);

  // Check for valid stored value (not NaN or out of a reasonable range)
  if (!isnan(storedValue) && storedValue > 0 && storedValue < 1000) {
    pumpPulsesPerGallon = storedValue;
  } else {
    pumpPulsesPerGallon = 10; // Default value
  }

  // Initialize SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("An Error has occurred mounting SPIFFS");
    return;
  }
}

void loop() {
  ArduinoOTA.handle(); // Handle OTA updates

  encoder.updateMovingAvgExp(); // This line is needed

  // Check for magnet presence periodically
  if (millis() - lastMagnetCheckTime >= magnetCheckInterval) {
    lastMagnetCheckTime = millis();
    checkMagnetPresence();
  }

  // Handle based on magnet presence
  if (magnetPresent) {
    // Normal operation

    // Read the current raw angle from the encoder
    currentAngle = encoder.angleR(U_DEG, false);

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