#include "wifi.h"
#include "config.h"

const char* ssid = "Fitt Net";
const char* password = "ybby2011";

WiFiServer telnetServer(23);
float cpuUsage = 0.0;
String uptime = "";

void setupWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    while (WiFi.waitForConnectResult() != WL_CONNECTED) {
        Serial.println("WiFi connection failed! Retrying...");
        delay(5000);
        WiFi.begin(ssid, password);
    }
    Serial.print("Connected to WiFi. IP address: ");
    Serial.println(WiFi.localIP());
}

String getUptime() {
    unsigned long totalSeconds = millis() / 1000;
    unsigned long days = totalSeconds / 86400;
    unsigned long hours = (totalSeconds % 86400) / 3600;
    unsigned long minutes = (totalSeconds % 3600) / 60;
    unsigned long seconds = totalSeconds % 60;

    String result = "";
    if (days > 0) {
        result += String(days) + "d ";
    }
    result += String(hours) + "h " + String(minutes) + "m " + String(seconds) + "s";
    return result;
}
