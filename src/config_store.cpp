#include "config_store.h"

#include <Preferences.h>
#include <string.h>
#include "rotor_calibration.h"

namespace config_store {
namespace {
Preferences prefs;
constexpr const char* kNs = "rotorcfg";
constexpr const char* kKeySchema = "schema";
constexpr const char* kKeyCalVer = "c_ver";
constexpr const char* kKeyCalOk = "c_ok";
constexpr const char* kKeyRawN = "c_rn";
constexpr const char* kKeyRawE = "c_re";
constexpr const char* kKeyDegN = "c_dn";
constexpr const char* kKeyDegE = "c_de";
constexpr const char* kKeyOff = "c_off";
constexpr const char* kKeyInv = "c_inv";
constexpr const char* kKeyMin = "c_min";
constexpr const char* kKeyMax = "c_max";
constexpr const char* kKeyWrap = "c_wrap";
constexpr const char* kKeyRevMs = "rev_ms";
constexpr const char* kKeyToMs = "to_ms";
constexpr const char* kKeyHwVal = "hw_val";
// v2
constexpr const char* kKeySsid = "w_ssid";
constexpr const char* kKeyPass = "w_pass";  // stored, never logged
constexpr const char* kKeyCall = "call";
constexpr const char* kKeyAnt = "ant";
constexpr const char* kKeyWCfg = "w_cfg";
constexpr const char* kKeyApSsid = "ap_ssid";
constexpr const char* kKeyTCal = "t_cal";
constexpr const char* kKeyTC0 = "tc0"; constexpr const char* kKeyTC1 = "tc1"; constexpr const char* kKeyTC2 = "tc2"; constexpr const char* kKeyTC3 = "tc3";
constexpr const char* kKeyTC4 = "tc4"; constexpr const char* kKeyTC5 = "tc5"; constexpr const char* kKeyTC6 = "tc6"; constexpr const char* kKeyTC7 = "tc7";

bool gReady = false;

void copyStr(char* dst, size_t dstSize, const String& src) {
  if (dstSize == 0) return;
  strncpy(dst, src.c_str(), dstSize - 1);
  dst[dstSize - 1] = '\0';
}
}  // namespace

StoredConfig defaults() {
  StoredConfig c;
  c.schemaVersion = kConfigSchemaVersion;
  c.calibration = rotor_logic::defaultCalibration();
  c.reversalDelayMs = 2000;
  c.motionTimeoutMs = 1000;
  c.hardwareValidated = false;  // NEVER assume validated
  c.wifiSsid[0] = '\0';
  c.wifiPass[0] = '\0';
  strncpy(c.callsign, "PU5ASM", sizeof(c.callsign) - 1);
  c.callsign[sizeof(c.callsign) - 1] = '\0';
  strncpy(c.antennaName, "Artur MS", sizeof(c.antennaName) - 1);
  c.antennaName[sizeof(c.antennaName) - 1] = '\0';
  c.wifiConfigured = false;
  strncpy(c.apSsid, "CYD-ROTOR-SETUP", sizeof(c.apSsid) - 1);
  c.apSsid[sizeof(c.apSsid) - 1] = '\0';
  c.touchCalibrated = false;
  for (int i=0;i<8;++i) c.touchCal[i]=0;
  return c;
}

bool begin() {
  gReady = prefs.begin(kNs, false);
  return gReady;
}

bool load(StoredConfig& out) {
  if (!gReady && !begin()) return false;
  out = defaults();
  out.schemaVersion = prefs.getUInt(kKeySchema, kConfigSchemaVersion);
  out.calibration.version = prefs.getUInt(kKeyCalVer, rotor_logic::kCalibrationVersion);
  out.calibration.calibrated = prefs.getBool(kKeyCalOk, false);
  out.calibration.rawNorth = static_cast<uint16_t>(prefs.getUShort(kKeyRawN, 0));
  out.calibration.rawEnd = static_cast<uint16_t>(prefs.getUShort(kKeyRawE, 4095));
  out.calibration.degNorth = prefs.getFloat(kKeyDegN, 0.0f);
  out.calibration.degEnd = prefs.getFloat(kKeyDegE, 359.0f);
  out.calibration.offsetDeg = prefs.getFloat(kKeyOff, 0.0f);
  out.calibration.invertDirection = prefs.getBool(kKeyInv, false);
  out.calibration.minLimitDeg = prefs.getFloat(kKeyMin, 0.0f);
  out.calibration.maxLimitDeg = prefs.getFloat(kKeyMax, 359.0f);
  out.calibration.wrapEnabled = prefs.getBool(kKeyWrap, false);
  out.reversalDelayMs = prefs.getUInt(kKeyRevMs, 2000);
  out.motionTimeoutMs = prefs.getUInt(kKeyToMs, 1000);
  out.hardwareValidated = prefs.getBool(kKeyHwVal, false);

  // v2 fields (safe defaults if missing from v1)
  copyStr(out.wifiSsid, sizeof(out.wifiSsid), prefs.getString(kKeySsid, ""));
  copyStr(out.wifiPass, sizeof(out.wifiPass), prefs.getString(kKeyPass, ""));
  copyStr(out.callsign, sizeof(out.callsign), prefs.getString(kKeyCall, ""));
  copyStr(out.antennaName, sizeof(out.antennaName), prefs.getString(kKeyAnt, ""));
  out.wifiConfigured = prefs.getBool(kKeyWCfg, false);
  copyStr(out.apSsid, sizeof(out.apSsid), prefs.getString(kKeyApSsid, "CYD-ROTOR-SETUP"));
  out.touchCalibrated = prefs.getBool(kKeyTCal, false);
  out.touchCal[0]=prefs.getUShort(kKeyTC0,0); out.touchCal[1]=prefs.getUShort(kKeyTC1,0); out.touchCal[2]=prefs.getUShort(kKeyTC2,0); out.touchCal[3]=prefs.getUShort(kKeyTC3,0);
  out.touchCal[4]=prefs.getUShort(kKeyTC4,0); out.touchCal[5]=prefs.getUShort(kKeyTC5,0); out.touchCal[6]=prefs.getUShort(kKeyTC6,0); out.touchCal[7]=prefs.getUShort(kKeyTC7,0);

  // Schema migration: accept v1/v2 -> v3 by keeping loaded fields.
  if (out.schemaVersion == 1 || out.schemaVersion == 2) {
    out.schemaVersion = kConfigSchemaVersion;
  } else if (out.schemaVersion != kConfigSchemaVersion) {
    bool hw = out.hardwareValidated;
    out = defaults();
    out.hardwareValidated = hw;
    return true;
  }

  if (!rotor_logic::isCalibrationValid(out.calibration)) {
    out.calibration = rotor_logic::defaultCalibration();
  }
  return true;
}

bool save(const StoredConfig& cfg) {
  if (!gReady && !begin()) return false;
  StoredConfig safe = cfg;
  safe.schemaVersion = kConfigSchemaVersion;
  if (!rotor_logic::isCalibrationValid(safe.calibration)) {
    safe.calibration.calibrated = false;
  }
  bool ok = true;
  ok &= prefs.putUInt(kKeySchema, safe.schemaVersion) > 0;
  ok &= prefs.putUInt(kKeyCalVer, safe.calibration.version) > 0;
  prefs.putBool(kKeyCalOk, safe.calibration.calibrated);
  prefs.putUShort(kKeyRawN, safe.calibration.rawNorth);
  prefs.putUShort(kKeyRawE, safe.calibration.rawEnd);
  prefs.putFloat(kKeyDegN, safe.calibration.degNorth);
  prefs.putFloat(kKeyDegE, safe.calibration.degEnd);
  prefs.putFloat(kKeyOff, safe.calibration.offsetDeg);
  prefs.putBool(kKeyInv, safe.calibration.invertDirection);
  prefs.putFloat(kKeyMin, safe.calibration.minLimitDeg);
  prefs.putFloat(kKeyMax, safe.calibration.maxLimitDeg);
  prefs.putBool(kKeyWrap, safe.calibration.wrapEnabled);
  prefs.putUInt(kKeyRevMs, safe.reversalDelayMs);
  prefs.putUInt(kKeyToMs, safe.motionTimeoutMs);
  prefs.putBool(kKeyHwVal, safe.hardwareValidated);
  // v2 - password stored but never logged
  prefs.putString(kKeySsid, safe.wifiSsid);
  prefs.putString(kKeyPass, safe.wifiPass);
  prefs.putString(kKeyCall, safe.callsign);
  prefs.putString(kKeyAnt, safe.antennaName);
  prefs.putBool(kKeyWCfg, safe.wifiConfigured);
  prefs.putString(kKeyApSsid, safe.apSsid);
  prefs.putBool(kKeyTCal, safe.touchCalibrated);
  prefs.putUShort(kKeyTC0,safe.touchCal[0]); prefs.putUShort(kKeyTC1,safe.touchCal[1]); prefs.putUShort(kKeyTC2,safe.touchCal[2]); prefs.putUShort(kKeyTC3,safe.touchCal[3]);
  prefs.putUShort(kKeyTC4,safe.touchCal[4]); prefs.putUShort(kKeyTC5,safe.touchCal[5]); prefs.putUShort(kKeyTC6,safe.touchCal[6]); prefs.putUShort(kKeyTC7,safe.touchCal[7]);
  return ok;
}

bool clear() {
  if (!gReady && !begin()) return false;
  return prefs.clear();
}

String safeSummary(const StoredConfig& cfg) {
  String s;
  s += "schema=" + String(cfg.schemaVersion);
  s += " hw=" + String(cfg.hardwareValidated ? "1" : "0");
  s += " cal=" + String(cfg.calibration.calibrated ? "1" : "0");
  s += " wifiCfg=" + String(cfg.wifiConfigured ? "1" : "0");
  s += " ssid=" + String(cfg.wifiSsid);
  s += " call=" + String(cfg.callsign);
  s += " ant=" + String(cfg.antennaName);
  // password intentionally omitted
  return s;
}

}  // namespace config_store