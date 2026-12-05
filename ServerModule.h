#ifndef SERVERMODULE_H
#define SERVERMODULE_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include "FileManager.h"

class ServerModule {
public:

  ServerModule();
  void begin(FileManager *fmanager);

private:

  AsyncWebServer server;
  FileManager *fileManager;

  String uploadName;
  size_t uploadSize;
  bool uploadOk = false;

  void setupRoutes();
};

#endif