#include "WifiManager.h"


void WifiManager::begin() {

  WiFi.persistent(false);

  WiFi.mode(WIFI_AP_STA);
  
  String ssid = "ESP-" + WiFi.macAddress().substring(9, 17);
  ssid.replace(":", "");
  WiFi.softAP(ssid.c_str());

}
