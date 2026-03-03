#include "webserver.h"
#include "config.h"
#include "flow.h"
#include "pump.h"
#include "encoder.h"
#include "wifi.h"
#include <WiFi.h>
#include <SPIFFS.h>
#include <EEPROM.h>

AsyncWebServer server(80);

void setupWebServer() {
    // Serve the dashboard HTML from SPIFFS
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(SPIFFS, "/index.html", "text/html");
    });

    // JSON data endpoint for the dashboard
    server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request) {
        String json = "{";
        json += "\"flowRateGPM\":" + String(flowRateGPM, 2) + ",";
        json += "\"totalVolumeGallons\":" + String(totalVolumeGallons, 2) + ",";
        json += "\"pumpPulsesPerGallon\":" + String(pumpPulsesPerGallon, 1) + ",";
        json += "\"pulseBuffer\":" + String(pulseBuffer) + ",";
        json += "\"totalPumpPulses\":" + String(totalPumpPulses) + ",";
        json += "\"magnetPresent\":" + String(magnetPresent ? "true" : "false") + ",";
        json += "\"agcValue\":" + String(agcValue) + ",";
        json += "\"wifiStatus\":\"" + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "\",";

        // SPIFFS storage info
        size_t totalBytes = SPIFFS.totalBytes();
        size_t usedBytes = SPIFFS.usedBytes();
        int storagePercent = (totalBytes > 0) ? (usedBytes * 100 / totalBytes) : 0;
        json += "\"storageStatus\":\"" + String(storagePercent) + "%\",";

        json += "\"cpuUsage\":\"" + String(cpuUsage, 1) + "%\",";
        json += "\"uptime\":\"" + uptime + "\"";
        json += "}";

        request->send(200, "application/json", json);
    });

    // Endpoint to update pump pulses per gallon
    server.on("/updatePumpPulsesPerGallon", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (request->hasParam("value")) {
            float newValue = request->getParam("value")->value().toFloat();
            if (newValue > 0 && newValue < 1000) {
                pumpPulsesPerGallon = newValue;
                EEPROM.put(0, pumpPulsesPerGallon);
                EEPROM.commit();
                request->send(200, "text/plain", "OK");
            } else {
                request->send(400, "text/plain", "Invalid value");
            }
        } else {
            request->send(400, "text/plain", "Missing value parameter");
        }
    });

    server.begin();
    Serial.println("Web server started");
}
