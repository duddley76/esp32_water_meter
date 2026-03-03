#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiServer.h>

extern WiFiServer telnetServer;
extern float cpuUsage;
extern String uptime;

void setupWiFi();
String getUptime();

#endif
