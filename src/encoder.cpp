#include "encoder.h"
#include "config.h"

// Initialize the encoder object
AMS_AS5048B encoder(0x40);  // Assuming default I2C address

// Define variables (as declared in header file)
float currentAngle = 0.0;
float previousAngle = 0.0;
float previousUnwrappedAngle = 0.0;
int rotationCount = 0;
long totalRotations = 0;
float unwrappedAngle = 0.0;

// Magnet Strength Monitoring
unsigned long lastMagnetCheckTime = 0;
bool magnetPresent = true;
byte agcValue = 0;
byte diagValue = 0;

// Function to get the raw encoder reading
float getRawEncoderReading() {
    return encoder.angleR(U_DEG, false);
}

// Function to initialize the encoder
void initializeEncoder() {
    Wire.begin();
    encoder.begin();
    encoder.updateMovingAvgExp(); // This line is needed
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