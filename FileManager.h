
#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

class FileManager {

public:

  // Estados generales
  enum class State {
    IDLE,
    BUSY,
    SUCCESS,
    FAILED
  };

  // Operaciones disponibles
  enum class Operation {
    NONE,
    INIT,
    LIST,
    USAGE,
    EXISTS,
    CREATE_DIRECTORY,
    UPLOAD,
    READ_FILE,
    WRITE_FILE,
    RENAME,
    MOVE,
    REMOVE
  };

  // Información global
  struct Status {
    Operation operation;
    State state;
    String message;
  };

  // Inicialización
  void begin();

  // Motor de operaciones asíncronas
  void start();

  // Obtener estado en formato JSON
  String getStatus();

  String usage();
  bool exists(const char *path);
  bool createDirectory(const String &path);
  bool rename(const String &oldPath, const String &newPath);
  String listFiles(const String &path);
  bool startRemove(const String &path);
  bool move(const String &oldPath, const String &newPath);

  File openFile(const String &path);


  // UPLOAD

  struct UploadInfo {
    String name;
    size_t size = 0;
    bool ok = false;
  };

  bool startUpload(const String &path);
  bool writeUpload(const uint8_t *data, size_t len);
  void endUpload();
  void cancelUpload();
  UploadInfo getUploadInfo() const;

private:

  static constexpr const char *PROTECTED_PATH = "/fe";

  // Estado inicial
  Status status = {
    Operation::NONE,
    State::IDLE,
    "Ready"
  };

  bool fsReady = false;

  // Control de operaciones
  bool startOperation(Operation operation);

  void finishOperation(
    bool success,
    const String &message);

  // Conversión de estados
  String getStateName() const;
  String getOperationName() const;
  
  // REMOVE
  //Protection
  bool isProtectedPath(const String &path);
  static constexpr uint8_t MAX_REMOVE_DEPTH = 8;

  String removePaths[MAX_REMOVE_DEPTH];
  uint8_t removeDepth = 0;

  void processRemove();

  // UPLOAD
  File uploadFile;
  UploadInfo uploadInfo;
};

#endif
