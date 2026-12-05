
#include "FileManager.h"

// --------------------------------------------------
// CONTROL DE OPERACIONES
// --------------------------------------------------

bool FileManager::startOperation(Operation operation) {

  if (status.state == State::BUSY) {
    return false;
  }

  status.operation = operation;
  status.state = State::BUSY;
  status.message = "Operation started";

  return true;
}

void FileManager::finishOperation(
  bool success,
  const String &message) {

  status.state = success
                   ? State::SUCCESS
                   : State::FAILED;

  status.message = message;
}

// --------------------------------------------------
// INICIALIZACIÓN
// --------------------------------------------------

void FileManager::begin() {

  if (!startOperation(Operation::INIT)) {
    return;
  }

  fsReady = LittleFS.begin();

  finishOperation(
    fsReady,
    fsReady ? "LittleFS ready" : "LittleFS mount failed");

  Serial.println(status.message);
}

// --------------------------------------------------
// MOTOR ASÍNCRONO
// --------------------------------------------------

void FileManager::start() {

  if (status.state != State::BUSY) {
    return;
  }

  switch (status.operation) {

    case Operation::REMOVE:
      processRemove();
      break;

    default:
      finishOperation(false, "Unknown operation");
      break;
  }
}

// --------------------------------------------------
// USAGE
// --------------------------------------------------

String FileManager::usage() {

  if (!startOperation(Operation::USAGE)) {
    return "{\"error\":\"FILEMANAGER BUSY\"}";
  }

  if (!fsReady) {
    finishOperation(false, "LittleFS not initialized");
    return "{\"error\":\"FILESYSTEM NOT READY\"}";
  }

  FSInfo info;

  if (!LittleFS.info(info) || info.totalBytes == 0) {
    finishOperation(false, "Unable to read filesystem information");
    return "{\"error\":\"USAGE ERROR\"}";
  }

  JsonDocument doc;

  doc["used"] = info.usedBytes;
  doc["total"] = info.totalBytes;
  doc["free"] = info.totalBytes - info.usedBytes;
  doc["percent"] = (info.usedBytes * 100.0) / info.totalBytes;

  String result;
  serializeJson(doc, result);

  finishOperation(true, "Usage retrieved");

  return result;
}

// --------------------------------------------------
// EXISTS
// --------------------------------------------------

bool FileManager::exists(const char *path) {

  if (!startOperation(Operation::EXISTS)) {
    return false;
  }

  if (!fsReady || path == nullptr || path[0] != '\0' && path[0] != '/') {

    finishOperation(false, "Invalid path or filesystem not ready");
    return false;
  }

  bool result = LittleFS.exists(path);

  finishOperation(
    true,
    result ? "Path exists" : "Path not found");

  return result;
}

// --------------------------------------------------
// CREATE
// --------------------------------------------------

bool FileManager::createDirectory(const String &path) {

  if (!startOperation(Operation::CREATE_DIRECTORY)) {
    return false;
  }

  if (!fsReady) {
    finishOperation(false, "Filesystem not ready");
    return false;
  }

  if (path.isEmpty() || path == "/" || !path.startsWith("/") || path.indexOf("..") >= 0 || path.indexOf('\\') >= 0) {

    finishOperation(false, "Invalid path");
    return false;
  }

  if (LittleFS.exists(path)) {
    finishOperation(false, "Path already exists");
    return false;
  }

  bool result = LittleFS.mkdir(path);

  finishOperation(
    result,
    result ? "Directory created" : "Directory creation failed");

  return result;
}

// --------------------------------------------------
// RENAME
// --------------------------------------------------

bool FileManager::rename(const String &oldPath, const String &newPath) {

  if (isProtectedPath(oldPath) || isProtectedPath(newPath)) {
    return false;
  }

  if (!startOperation(Operation::RENAME)) {
    return false;
  }

  if (!fsReady) {
    finishOperation(false, "Filesystem not ready");
    return false;
  }

  if (oldPath.isEmpty() || newPath.isEmpty() || oldPath == "/" || newPath == "/" || !oldPath.startsWith("/") || !newPath.startsWith("/") || oldPath.indexOf("..") >= 0 || newPath.indexOf("..") >= 0 || oldPath.indexOf('\\') >= 0 || newPath.indexOf('\\') >= 0) {

    finishOperation(false, "Invalid path");
    return false;
  }

  if (!LittleFS.exists(oldPath)) {
    finishOperation(false, "Source not found");
    return false;
  }

  if (LittleFS.exists(newPath)) {
    finishOperation(false, "Destination already exists");
    return false;
  }

  bool result = LittleFS.rename(oldPath, newPath);

  finishOperation(
    result,
    result ? "Renamed successfully" : "Rename failed");

  return result;
}


// --------------------------------------------------
// MOVE
// --------------------------------------------------


bool FileManager::move(const String &oldPath, const String &newPath) {


  // if (isProtectedPath(oldPath) || isProtectedPath(newPath)) {
  //   return false;
  // }

  if (!startOperation(Operation::MOVE))
    return false;

  // Validar rutas.
  if (oldPath.isEmpty() || newPath.isEmpty() || !oldPath.startsWith("/") || !newPath.startsWith("/") || oldPath == "/" || newPath == "/" || oldPath == newPath || oldPath.indexOf("..") >= 0 || newPath.indexOf("..") >= 0 || oldPath.indexOf('\\') >= 0 || newPath.indexOf('\\') >= 0) {

    finishOperation(false, "Invalid path");
    return false;
  }

  // Comprobar origen.
  File source = LittleFS.open(oldPath, "r");

  if (!source) {
    finishOperation(false, "Source not found");
    return false;
  }

  bool isDirectory = source.isDirectory();
  source.close();

  // Evitar mover un directorio dentro de sí mismo.
  if (isDirectory && newPath.startsWith(oldPath + "/")) {
    finishOperation(false, "Cannot move directory into itself");
    return false;
  }

  // Comprobar destino.
  if (LittleFS.exists(newPath)) {
    finishOperation(false, "Destination already exists");
    return false;
  }

  // Ejecutar movimiento.
  bool result = LittleFS.rename(oldPath, newPath);

  finishOperation(
    result,
    result ? "Move successful" : "Move failed");

  return result;
}

// --------------------------------------------------
// REMOVE
// --------------------------------------------------

bool FileManager::isProtectedPath(const String &path) {
  return path == PROTECTED_PATH || path.startsWith(String(PROTECTED_PATH) + "/");
}


bool FileManager::startRemove(const String &path) {

  // if (isProtectedPath(path)) {
  //   finishOperation(false, "Protected path");
  //   return false;
  // }

  if (!startOperation(Operation::REMOVE))
    return false;

  if (path.isEmpty() || !path.startsWith("/") || path == "/" || path.indexOf("..") >= 0 || path.indexOf('\\') >= 0) {
    finishOperation(false, "Invalid path");
    return false;
  }

  File file = LittleFS.open(path, "r");

  if (!file) {
    finishOperation(false, "File not found");
    return false;
  }

  bool isDirectory = file.isDirectory();
  file.close();

  if (!isDirectory) {
    bool removed = LittleFS.remove(path);
    finishOperation(
      removed,
      removed ? "File removed" : "File removal failed");
    return removed;
  }

  removePaths[0] = path;
  removeDepth = 1;

  return true;
}

void FileManager::processRemove() {

  if (removeDepth == 0) {
    finishOperation(false, "Invalid remove state");
    return;
  }

  uint8_t index = removeDepth - 1;
  String currentPath = removePaths[index];

  Dir dir = LittleFS.openDir(currentPath);

  if (dir.next()) {

    String name = dir.fileName();
    bool isDirectory = dir.isDirectory();

    dir = Dir();

    String entryPath = currentPath + "/" + name;

    if (isDirectory) {

      if (removeDepth >= MAX_REMOVE_DEPTH) {
        finishOperation(false, "Maximum directory depth exceeded");
        return;
      }

      removePaths[removeDepth] = entryPath;
      removeDepth++;

      return;
    }

    if (!LittleFS.remove(entryPath)) {
      finishOperation(false, "File removal failed");
      return;
    }

    return;
  }

  dir = Dir();

  bool removed = LittleFS.rmdir(currentPath);

  if (!removed && LittleFS.exists(currentPath)) {
    finishOperation(false, "Directory removal failed");
    return;
  }

  removeDepth--;

  if (removeDepth == 0) {
    finishOperation(true, "Directory removed");
  }
}

// --------------------------------------------------
//  UPLOAD
// --------------------------------------------------

bool FileManager::startUpload(const String &path) {

  if (!startOperation(Operation::UPLOAD))
    return false;

  uploadInfo.name = path;
  uploadInfo.size = 0;
  uploadInfo.ok = false;

  if (!fsReady) {
    finishOperation(false, "Filesystem not ready");
    return false;
  }

  if (path.isEmpty() || !path.startsWith("/") || path == "/" || path.indexOf("..") >= 0 || path.indexOf('\\') >= 0) {

    finishOperation(false, "Invalid upload path");
    return false;
  }

  uploadFile = LittleFS.open(path, "w");

  if (!uploadFile) {
    finishOperation(false, "Cannot create file");
    return false;
  }

  uploadInfo.ok = true;
  status.message = "Uploading";

  return true;
}

bool FileManager::writeUpload(const uint8_t *data, size_t len) {

  if (!uploadInfo.ok || !uploadFile)
    return false;

  size_t written = uploadFile.write(data, len);

  if (written != len) {
    uploadInfo.ok = false;
    status.message = "Upload write failed";
    return false;
  }

  uploadInfo.size += written;

  status.message = "Uploading: " + String(uploadInfo.size) + " bytes";

  return true;
}

void FileManager::endUpload() {

  if (uploadFile) {
    uploadFile.close();
  }

  bool success = uploadInfo.ok;

  uploadInfo.ok = success;

  finishOperation(
    success,
    success ? "Upload successful" : "Upload failed");
}

void FileManager::cancelUpload() {

  if (uploadFile) {
    uploadFile.close();
  }

  uploadInfo.ok = false;

  finishOperation(false, "Upload cancelled");
}

FileManager::UploadInfo FileManager::getUploadInfo() const {
  return uploadInfo;
}

// --------------------------------------------------
//  DOWNLOAD
// --------------------------------------------------

File FileManager::openFile(const String &path) {

  // Comprobar sistema de archivos.
  if (!fsReady)
    return File();

  // Validar ruta.
  if (path.isEmpty() || !path.startsWith("/") || path == "/" || path.indexOf("..") >= 0 || path.indexOf('\\') >= 0) {

    return File();
  }

  // Abrir archivo.
  File file = LittleFS.open(path, "r");

  if (!file)
    return File();

  // No permitir directorios.
  if (file.isDirectory()) {
    file.close();
    return File();
  }

  return file;
}

// --------------------------------------------------
// CONVERTIR ESTADO A TEXTO
// --------------------------------------------------

String FileManager::getStateName() const {

  switch (status.state) {
    case State::IDLE: return "IDLE";
    case State::BUSY: return "BUSY";
    case State::SUCCESS: return "SUCCESS";
    case State::FAILED: return "FAILED";
    default: return "UNKNOWN";
  }
}

// --------------------------------------------------
// CONVERTIR OPERACIÓN A TEXTO
// --------------------------------------------------

String FileManager::getOperationName() const {

  switch (status.operation) {
    case Operation::NONE: return "NONE";
    case Operation::INIT: return "INIT";
    case Operation::LIST: return "LIST";
    case Operation::USAGE: return "USAGE";
    case Operation::EXISTS: return "EXISTS";
    case Operation::CREATE_DIRECTORY: return "CREATE_DIRECTORY";
    case Operation::UPLOAD: return "UPLOAD";
    case Operation::READ_FILE: return "READ_FILE";
    case Operation::WRITE_FILE: return "WRITE_FILE";
    case Operation::RENAME: return "RENAME";
    case Operation::MOVE: return "MOVE";
    case Operation::REMOVE: return "REMOVE";
    default: return "UNKNOWN";
  }
}

// --------------------------------------------------
// OBTENER ESTADO JSON
// --------------------------------------------------

String FileManager::getStatus() {

  JsonDocument doc;

  doc["operation"] = getOperationName();
  doc["state"] = getStateName();
  doc["message"] = status.message;

  String result;
  serializeJson(doc, result);

  return result;
}

String FileManager::listFiles(const String &path) {

  if (!startOperation(Operation::LIST))
    return "{\"error\":\"FILEMANAGER BUSY\"}";

  if (!fsReady) {
    finishOperation(false, "Filesystem not ready");
    return "{\"error\":\"FILESYSTEM NOT READY\"}";
  }

  if (path.isEmpty() || !path.startsWith("/") || path.indexOf("..") >= 0 || path.indexOf('\\') >= 0) {

    finishOperation(false, "Invalid path");
    return "{\"error\":\"INVALID PATH\"}";
  }

  File directory = LittleFS.open(path, "r");

  if (!directory || !directory.isDirectory()) {
    if (directory) directory.close();

    finishOperation(false, "Directory not found");
    return "{\"error\":\"DIRECTORY NOT FOUND\"}";
  }

  directory.close();

  Dir dir = LittleFS.openDir(path);

  JsonDocument doc;
  JsonArray entries = doc.to<JsonArray>();

  while (dir.next()) {

    JsonObject entry = entries.add<JsonObject>();

    entry["name"] = dir.fileName();
    entry["size"] = dir.fileSize();
    entry["isDirectory"] = dir.isDirectory();
  }

  String result;
  serializeJson(doc, result);

  finishOperation(true, "Directory listing completed");

  return result;
}
