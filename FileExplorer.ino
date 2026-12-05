#include "FileManager.h"
#include "WifiManager.h"
#include "ServerModule.h"

FileManager fileManager;
WifiManager wifiManager;
ServerModule serverModule;

void setup() {

  Serial.begin(9600);

  fileManager.begin();
  wifiManager.begin();
  serverModule.begin(&fileManager);


}

void loop() {

  fileManager.start();

}
