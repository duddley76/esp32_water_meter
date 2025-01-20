#include "wifi.h"
#include "config.h"

const char* ssid = "Fitt Net";
const char* password = "ybby2011";

float cpuUsage = 0.0;
String uptime = "";

void setupWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    while (WiFi.waitForConnectResult() != WL_CONNECTED) {