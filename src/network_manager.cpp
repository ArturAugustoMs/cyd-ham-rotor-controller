#include "network_manager.h"

#include <WiFi.h>

bool NetworkManager::begin(const config_store::StoredConfig& cfg) {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_AP_STA);

  bool apOk = startAp(cfg);
  bool staOk = false;
  if (cfg.wifiConfigured && strlen(cfg.wifiSsid) > 0) {
    staOk = startSta(cfg);
  }
  apMode_ = apOk;
  staAttempted_ = cfg.wifiConfigured;
  lastAttemptMs_ = millis();
  return apOk || staOk;
}

bool NetworkManager::startAp(const config_store::StoredConfig& cfg) {
  const char* ssid = (strlen(cfg.apSsid) > 0) ? cfg.apSsid : "CYD-ROTOR-SETUP";
  // Open AP for first-setup simplicity; can be hardened later. No password logged.
  bool ok = WiFi.softAP(ssid);
  Serial.printf("[WIFI] AP %s: %s ip=%s\n", ssid, ok ? "OK" : "FAIL", WiFi.softAPIP().toString().c_str());
  return ok;
}

bool NetworkManager::startSta(const config_store::StoredConfig& cfg) {
  if (strlen(cfg.wifiSsid) == 0) return false;
  Serial.printf("[WIFI] STA connecting to SSID='%s' (password omitted)\n", cfg.wifiSsid);
  WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
  return true;
}

void NetworkManager::update(uint32_t nowMs) {
  if (isStaConnected()) {
    retryCount_ = 0;
    nextRetryMs_ = 15000;
    return;
  }
  if (!staAttempted_) return;
  if ((nowMs - lastAttemptMs_) < nextRetryMs_) return;
  lastAttemptMs_ = nowMs;
  retryCount_++;
  nextRetryMs_ = min<uint32_t>(nextRetryMs_ * 2, 120000);
  Serial.printf("[WIFI] STA retry %lu (password omitted)\n", (unsigned long)retryCount_);
  WiFi.disconnect(false, false);
  WiFi.reconnect();
}

bool NetworkManager::isStaConnected() const { return WiFi.status() == WL_CONNECTED; }

String NetworkManager::ipString() const {
  if (isStaConnected()) return WiFi.localIP().toString();
  return WiFi.softAPIP().toString();
}

String NetworkManager::statusString() const {
  if (isStaConnected()) return "STA_CONNECTED";
  if (apMode_) return "AP_MODE";
  return "DISCONNECTED";
}