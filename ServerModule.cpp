#include "LittleFS.h"
#include "core_esp8266_features.h"
#include "ServerModule.h"

ServerModule::ServerModule()
  : server(80) {}

void ServerModule::begin(FileManager *fmanager) {
  fileManager = fmanager;
  setupRoutes();
  server.begin();
}

void ServerModule::setupRoutes() {

  struct UploadRequestState {
    bool started = false;
    bool failed = false;
  };

  server.on("/fs/exists", HTTP_GET, [this](AsyncWebServerRequest *request) {
    if (!request->hasParam("path")) {
      request->send(400, "application/json", "{\"success\":false,\"exists\":false,\"message\":\"Missing path\"}");
      return;
    }

    String path = request->getParam("path")->value();

    bool result = fileManager->exists(path.c_str());

    StaticJsonDocument<128> doc;

    doc["success"] = true;
    doc["exists"] = result;

    String response;
    serializeJson(doc, response);

    request->send(200, "application/json", response);
  });

  server.on("/fs/status", HTTP_GET, [this](AsyncWebServerRequest *request) {
    request->send(200, "application/json", fileManager->getStatus());
  });

  server.on("/fs/list", HTTP_GET, [this](AsyncWebServerRequest *request) {
    String path = "/";
    if (request->hasParam("path")) {
      path = request->getParam("path")->value();
    }

    String result = fileManager->listFiles(path);
    request->send(200, "application/json", result);
  });

  server.on("/fs/mkdir", HTTP_POST, [this](AsyncWebServerRequest *request) {
    if (!request->hasParam("path", true)) {
      request->send(400, "application/json", "{\"error\":\"Missing path\"}");
      return;
    }

    String path = request->getParam("path", true)->value();
    bool result = fileManager->createDirectory(path);

    if (result) {
      request->send(200, "application/json", "{\"success\":true,\"message\":\"Directory created\"}");
    } else {
      request->send(400, "application/json", fileManager->getStatus());
    }
  });

  server.on("/fs/remove", HTTP_POST, [this](AsyncWebServerRequest *request) {
    if (!request->hasParam("path", true)) {
      request->send(400, "application/json", "{\"error\":\"Missing path\"}");
      return;
    }

    String path = request->getParam("path", true)->value();

    if (!fileManager->startRemove(path)) {
      request->send(409, "application/json", fileManager->getStatus());
      return;
    }

    request->send(202, "application/json", "{\"success\":true,\"message\":\"Removal started\"}");
  });

  server.on("/fs/rename", HTTP_POST, [this](AsyncWebServerRequest *request) {
    if (!request->hasParam("oldPath", true) || !request->hasParam("newPath", true)) {
      request->send(400, "application/json", "{\"success\":false,\"message\":\"Missing parameters\"}");
      return;
    }

    String oldPath = request->getParam("oldPath", true)->value();
    String newPath = request->getParam("newPath", true)->value();
    bool result = fileManager->rename(oldPath, newPath);

    if (result) {
      request->send(200, "application/json", "{\"success\":true,\"message\":\"Rename successful\"}");
    } else {
      request->send(400, "application/json", "{\"success\":false,\"message\":\"Rename failed\"}");
    }
  });

  server.on("/fs/move", HTTP_POST, [this](AsyncWebServerRequest *request) {
    if (!request->hasParam("oldPath", true) || !request->hasParam("newPath", true)) {
      request->send(400, "application/json", "{\"success\":false,\"message\":\"Missing parameters\"}");
      return;
    }

    String oldPath = request->getParam("oldPath", true)->value();
    String newPath = request->getParam("newPath", true)->value();
    bool result = fileManager->move(oldPath, newPath);

    if (result) {
      request->send(200, "application/json", "{\"success\":true,\"message\":\"Move successful\"}");
    } else {
      request->send(400, "application/json", "{\"success\":false,\"message\":\"Move failed\"}");
    }
  });

  server.on("/fs/usage", HTTP_GET, [this](AsyncWebServerRequest *request) {
    request->send(200, "application/json", fileManager->usage());
  });

  server.on("/reboot", HTTP_POST, [this](AsyncWebServerRequest *request) {
    request->send(200, "application/json", "{\"status\":\"reboot\"}");
    ESP.restart();
  });

  server.on(
    "/fs/upload", HTTP_POST, [this](AsyncWebServerRequest *request) {
      auto *state = static_cast<UploadRequestState *>(request->_tempObject);
      bool success = state && state->started && !state->failed;

      FileManager::UploadInfo info = fileManager->getUploadInfo();

      StaticJsonDocument<192> doc;
      doc["success"] = success;
      doc["name"] = success ? info.name : "";
      doc["size"] = success ? info.size : 0;

      if (!success) {
        doc["message"] = "Upload failed";
      }

      String response;
      serializeJson(doc, response);

      // Liberar estado de esta petición.
      delete state;
      request->_tempObject = nullptr;

      request->send(success ? 200 : 500, "application/json", response);
    },

    // Recepción de fragmentos.
    [this](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      auto *state = static_cast<UploadRequestState *>(request->_tempObject);

      // Primer fragmento.
      if (index == 0) {
        state = new UploadRequestState();
        request->_tempObject = state;

        // Validar parámetros.
        if (!request->hasParam("path", true) || !request->hasParam("overwrite", true)) {
          Serial.println("UPLOAD: Missing parameters");
          state->failed = true;
          return;
        }

        String path = request->getParam("path", true)->value();
        String overwrite = request->getParam("overwrite", true)->value();

        // Validar sobrescritura.
        if (LittleFS.exists(path) && overwrite != "true") {
          Serial.println("UPLOAD: File already exists");
          state->failed = true;
          return;
        }

        // Iniciar carga.
        if (!fileManager->startUpload(path)) {
          Serial.println("UPLOAD: START FAILED");
          state->failed = true;
          return;
        }

        state->started = true;
        Serial.printf("UPLOAD START: %s\n", path.c_str());
      }

      // Comprobar estado de esta petición.
      if (!state || state->failed || !state->started) {
        return;
      }

      // Escribir fragmento.
      if (len > 0) {
        if (!fileManager->writeUpload(data, len)) {
          Serial.println("UPLOAD: WRITE FAILED");
          fileManager->cancelUpload();
          state->failed = true;
          return;
        }
      }

      // Último fragmento.
      if (final) {
        fileManager->endUpload();

        FileManager::UploadInfo info = fileManager->getUploadInfo();
        if (!info.ok) {
          state->failed = true;
          return;
        }

        Serial.println("UPLOAD FINISHED");
      }
    });

  server.on("/fs/download", HTTP_GET, [this](AsyncWebServerRequest *request) {
    if (!request->hasParam("path")) {
      request->send(400, "application/json", "{\"success\":false,\"message\":\"Missing path\"}");
      return;
    }

    String path = request->getParam("path")->value();
    File file = fileManager->openFile(path);

    if (!file) {
      request->send(404, "application/json", "{\"success\":false,\"message\":\"File not found\"}");
      return;
    }

    file.close();
    request->send(LittleFS, path, "application/octet-stream", true);
  });

  // File Explorer
  server.serveStatic("/fe/", LittleFS, "/fe/").setDefaultFile("index.html");

  // Aplicación principal
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  server.onNotFound([this](AsyncWebServerRequest *request) {
    if (request->url() == "/") {
      request->send(200, "text/html",
                    "<!DOCTYPE html>"
                    "<html lang='es'>"
                    "<head>"
                    "<meta charset='UTF-8'>"
                    "<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
                    "<title>Bienvenido</title>"
                    "<style>"
                    "body {"
                    "  margin: 0;"
                    "  min-height: 100vh;"
                    "  display: flex;"
                    "  justify-content: center;"
                    "  align-items: center;"
                    "  font-family: Arial, sans-serif;"
                    "  background: #f1f5f9;"
                    "  color: #1e293b;"
                    "}"
                    ".container {"
                    "  text-align: center;"
                    "  padding: 40px;"
                    "}"
                    "h1 {"
                    "  font-size: 32px;"
                    "  margin-bottom: 12px;"
                    "}"
                    "p {"
                    "  color: #64748b;"
                    "  margin-bottom: 30px;"
                    "}"
                    "a {"
                    "  display: inline-block;"
                    "  padding: 13px 30px;"
                    "  background: #2563eb;"
                    "  color: white;"
                    "  text-decoration: none;"
                    "  border-radius: 8px;"
                    "  font-size: 16px;"
                    "  font-weight: bold;"
                    "  transition: background 0.2s;"
                    "}"
                    "a:hover {"
                    "  background: #1d4ed8;"
                    "}"
                    "</style>"
                    "</head>"
                    "<body>"
                    "<div class='container'>"
                    "<h1>Bienvenido</h1>"
                    "<p>Accede al administrador de archivos de tu dispositivo.</p>"
                    "<a href='/fe/'>Continuar</a>"
                    "</div>"
                    "</body>"
                    "</html>");
      return;
    }

    request->send(404, "text/plain", "Not found");
  });

  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
}