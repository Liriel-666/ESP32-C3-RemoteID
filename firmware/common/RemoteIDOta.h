#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <Update.h>
#include <Updater_Signing.h>

// The verifier uses Espressif Arduino-ESP32 UPDATE_SIGN (RSA-PSS/SHA-256).
// The update image is the app .bin followed by a fixed 512-byte signature block.
class RemoteIDOta {
 public:
  RemoteIDOta(WebServer &server, const uint8_t *publicKey, size_t publicKeyLen)
      : server_(server), verifier_(publicKey, publicKeyLen, HASH_SHA256) {}

  bool begin() {
    if (!Update.installSignature(&verifier_)) return false;
    server_.on("/update", HTTP_GET, [this]() { sendForm(); });
    server_.on("/update", HTTP_POST, [this]() { finishRequest(); },
               [this]() { receiveUpload(); });
    return true;
  }

 private:
  WebServer &server_;
  UpdaterRSAVerifier verifier_;
  bool uploadStarted_ = false;
  bool uploadOk_ = false;
  bool updateFinished_ = false;

  void sendForm() {
    server_.send(200, "text/html; charset=utf-8",
      "<!doctype html><meta charset='utf-8'><meta name='viewport' content='width=device-width'>"
      "<title>Remote ID Update</title><main style='font:16px sans-serif;max-width:420px;margin:2em auto'>"
      "<h2>Signiertes Firmware-Update</h2>"
      "<p>Nur ein vom eingebetteten RSA-Schluessel signiertes Image wird akzeptiert.</p>"
      "<form method='post' action='/update' enctype='multipart/form-data'>"
      "<input type='file' name='firmware' accept='.bin' required>"
      "<p><button type='submit'>Update installieren</button></p></form>"
      "<p><a href='/'>Zur Konfiguration</a></p></main>");
  }

  void receiveUpload() {
    HTTPUpload &upload = server_.upload();
    if (upload.status == UPLOAD_FILE_START) {
      uploadStarted_ = false;
      uploadOk_ = false;
      updateFinished_ = false;
      // WebServer sets totalSize to zero at UPLOAD_FILE_START and only
      // accumulates it while receiving chunks. Reserve the available OTA
      // partition now; validate the actual image length at UPLOAD_FILE_END.
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
        Update.abort();
        return;
      }
      uploadStarted_ = true;
      uploadOk_ = true;
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (!uploadStarted_ || !uploadOk_ ||
          Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        uploadOk_ = false;
        Update.abort();
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (upload.totalSize <= 512) {
        uploadOk_ = false;
        Update.abort();
      } else if (uploadStarted_ && uploadOk_ && Update.end(true) && Update.isFinished()) {
        updateFinished_ = true; // Update.end verifies the signature before activation.
      } else {
        uploadOk_ = false;
        Update.abort();
      }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
      uploadOk_ = false;
      Update.abort();
    }
  }

  void finishRequest() {
    if (!uploadOk_ || !updateFinished_) {
      server_.send(400, "text/plain; charset=utf-8",
                   "Update abgelehnt: Upload unvollstaendig oder Signatur ungueltig.");
      return;
    }
    server_.send(200, "text/plain; charset=utf-8",
                 "Signatur gueltig. Neustart mit neuer Firmware.");
    delay(300);
    ESP.restart();
  }
};
