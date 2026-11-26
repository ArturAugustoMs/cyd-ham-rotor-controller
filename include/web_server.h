#pragma once

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include "calibration_manager.h"
#include "config_store.h"
#include "network_manager.h"
#include "rotor_controller.h"

class RotorWebServer {
 public:
  bool begin(RotorController* rotor, NetworkManager* net, config_store::StoredConfig* cfg, CalibrationManager* cal);
  void update(uint32_t nowMs);
  void broadcastState(uint32_t nowMs);
  bool consumeTouchCalibrationRequest();

 private:
  void setupRoutes();
  void handleWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type, void* arg, uint8_t* data, size_t len);
  void handleWsMessage(AsyncWebSocketClient* client, uint8_t* data, size_t len);
  void sendStateToClient(AsyncWebSocketClient* client);
  void sendAck(AsyncWebSocketClient* client, const char* cmd, bool ok, const char* err = "");
  bool canAcceptMotionCommand(uint32_t clientId, String& reason);
  void markMotionClient(uint32_t clientId, uint32_t nowMs);
  void clearMotionClient(uint32_t clientId);
  void checkSessionTimeouts(uint32_t nowMs);

  AsyncWebServer server_{80};
  AsyncWebSocket ws_{"/ws"};
  RotorController* rotor_ = nullptr;
  NetworkManager* net_ = nullptr;
  config_store::StoredConfig* cfg_ = nullptr;
  CalibrationManager* cal_ = nullptr;
  uint32_t lastBroadcastMs_ = 0;
  bool touchCalRequest_ = false;

  struct MotionSession {
    uint32_t clientId = 0;
    uint32_t lastHeartbeatMs = 0;
    uint32_t lastCmdMs = 0;
    bool active = false;
  };
  static constexpr size_t kMaxSessions = 4;
  static constexpr uint32_t kMinCmdIntervalMs = 100;
  MotionSession sessions_[kMaxSessions];
};