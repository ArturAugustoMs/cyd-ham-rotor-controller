#include "ui_controller.h"

#include <LovyanGFX.hpp>
#include <math.h>
#include "app_config.h"
#include "display_hal.h"
#include "rotor_calibration.h"
#include "touch_hal.h"

extern LGFX_Device& displayGetDevice();

namespace {
constexpr uint16_t C_BG = TFT_BLACK;
constexpr uint16_t C_PANEL = 0x10A2;  // dark gray-blue
constexpr uint16_t C_ACCENT = 0x07F5; // cyan-ish
constexpr uint16_t C_WARN = TFT_ORANGE;
constexpr uint16_t C_DANGER = TFT_RED;
constexpr uint16_t C_OK = TFT_GREEN;

const char* motionText(MotionRequest m) {
  switch (m) { case MotionRequest::CW: return "CW"; case MotionRequest::CCW: return "CCW"; case MotionRequest::STOP: return "STOP"; default: return "NONE"; }
}
const char* faultText(RotorFault f) {
  switch (f) {
    case RotorFault::HARDWARE_VALIDATION_PENDING: return "HW PENDING";
    case RotorFault::CALIBRATION_MISSING: return "CAL MISSING";
    case RotorFault::CALIBRATION_INVALID: return "CAL INVALID";
    case RotorFault::ADC_OVER_VOLTAGE: return "ADC OVER V";
    case RotorFault::LIMIT_VIOLATION: return "LIMIT";
    case RotorFault::SAFETY_INTERLOCK: return "INTERLOCK";
    default: return "NONE";
  }
}
}  // namespace

void UiController::begin(RotorController* rotor, config_store::StoredConfig* cfg, CalibrationManager* cal) {
  rotor_ = rotor;
  cfg_ = cfg;
  cal_ = cal;
  screen_ = (cfg_ && !cfg_->wifiConfigured) ? Screen::SETUP : Screen::MAIN;
  staticDrawn_ = false;
}

bool UiController::hit(int16_t x, int16_t y, int16_t rx, int16_t ry, int16_t rw, int16_t rh) {
  return x >= rx && x < (rx + rw) && y >= ry && y < (ry + rh);
}

void UiController::drawCompass(int16_t cx, int16_t cy, int16_t r, float az, bool valid) {
  auto& d = displayGetDevice();
  d.fillCircle(cx, cy, r + 2, C_PANEL);
  d.drawCircle(cx, cy, r, TFT_DARKGREY);
  d.drawCircle(cx, cy, r - 1, TFT_DARKGREY);
  for (int deg = 0; deg < 360; deg += 10) {
    float a = (deg - 90) * 0.0174532925f;
    int16_t x1 = cx + cosf(a) * (r - 6);
    int16_t y1 = cy + sinf(a) * (r - 6);
    int16_t x2 = cx + cosf(a) * r;
    int16_t y2 = cy + sinf(a) * r;
    d.drawLine(x1, y1, x2, y2, deg % 30 == 0 ? TFT_LIGHTGREY : TFT_DARKGREY);
  }
  d.setTextDatum(textdatum_t::middle_center);
  d.setTextColor(TFT_WHITE, C_PANEL);
  d.drawString("N", cx, cy - r + 14);
  d.drawString("S", cx, cy + r - 14);
  d.drawString("E", cx + r - 14, cy);
  d.drawString("W", cx - r + 14, cy);
  d.setTextDatum(textdatum_t::top_left);

  if (valid) {
    float a = (az - 90.0f) * 0.0174532925f;
    int16_t nx = cx + cosf(a) * (r - 18);
    int16_t ny = cy + sinf(a) * (r - 18);
    int16_t tx1 = cx + cosf(a + 2.5f) * 8;
    int16_t ty1 = cy + sinf(a + 2.5f) * 8;
    int16_t tx2 = cx + cosf(a - 2.5f) * 8;
    int16_t ty2 = cy + sinf(a - 2.5f) * 8;
    d.fillTriangle(nx, ny, tx1, ty1, tx2, ty2, C_ACCENT);
    d.drawLine(cx, cy, nx, ny, C_ACCENT);
  } else {
    d.setTextDatum(textdatum_t::middle_center);
    d.setTextColor(C_WARN, C_PANEL);
    d.drawString("NO POS", cx, cy);
    d.setTextDatum(textdatum_t::top_left);
  }
}

void UiController::drawMainStatic() {
  auto& d = displayGetDevice();
  d.fillScreen(C_BG);
  d.fillRect(0, 0, 320, 28, C_PANEL);
  d.setTextColor(TFT_WHITE, C_PANEL);
  d.setCursor(6, 8); d.print("CYD HAM ROTOR");
  d.setCursor(220, 8); d.setTextColor(C_WARN, C_PANEL); d.print("PWR OFF");

  // buttons
  d.fillRoundRect(8, 184, 96, 48, 8, 0x4015);   // CCW
  d.fillRoundRect(112, 184, 96, 48, 8, 0x7800); // STOP
  d.fillRoundRect(216, 184, 96, 48, 8, 0x03ED); // CW
  d.setTextDatum(textdatum_t::middle_center);
  d.setTextColor(TFT_WHITE, 0x4015); d.drawString("CCW", 56, 208);
  d.setTextColor(TFT_WHITE, 0x7800); d.drawString("STOP", 160, 208);
  d.setTextColor(TFT_WHITE, 0x03ED); d.drawString("CW", 264, 208);
  d.setTextDatum(textdatum_t::top_left);

  d.fillRoundRect(250, 4, 64, 20, 4, 0x4015);
  d.setTextDatum(textdatum_t::middle_center); d.setTextColor(TFT_WHITE,0x4015); d.drawString("INFO",282,14); d.setTextDatum(textdatum_t::top_left);
  d.setTextColor(TFT_DARKGREY, C_BG);
  d.setCursor(8, 170); d.print("Hold = MOTION_REQUESTED only. GPIO35/relays pending validation.");
  staticDrawn_ = true;
}

void UiController::drawSetupStatic() {
  auto& d = displayGetDevice();
  d.fillScreen(C_BG);
  d.fillRect(0,0,320,28,C_PANEL);
  d.setTextColor(TFT_WHITE,C_PANEL); d.setCursor(6,8); d.print(setupPage_==0?"SETUP / CAL":"SETUP / LIMITS");
  d.fillRoundRect(186,4,58,20,4,0x2945); d.fillRoundRect(250,4,64,20,4,0x4015);
  d.setTextDatum(textdatum_t::middle_center); d.setTextColor(TFT_WHITE,0x2945); d.drawString(setupPage_==0?"LIM":"CAL",215,14);
  d.setTextColor(TFT_WHITE,0x4015); d.drawString("BACK",282,14); d.setTextDatum(textdatum_t::top_left);
  d.setTextColor(TFT_SILVER,C_BG); d.setCursor(8,32); d.print("AP: CYD-ROTOR-SETUP | Web / para Wi-Fi/ID");

  if (setupPage_ == 0) {
    d.fillRoundRect(8,50,98,34,6,0x03ED); d.fillRoundRect(110,50,98,34,6,0x4015); d.fillRoundRect(212,50,100,34,6,0x5AEB);
    d.fillRoundRect(8,88,98,34,6,0x7800); d.fillRoundRect(110,88,98,34,6,0x2945); d.fillRoundRect(212,88,100,34,6,0x2945);
    d.setTextDatum(textdatum_t::middle_center);
    d.setTextColor(TFT_WHITE,0x03ED); d.drawString("CAP N",57,67);
    d.setTextColor(TFT_WHITE,0x4015); d.drawString("CAP E",159,67);
    d.setTextColor(TFT_WHITE,0x5AEB); d.drawString("SAVE",262,67);
    d.setTextColor(TFT_WHITE,0x7800); d.drawString("CLEAR",57,105);
    d.setTextColor(TFT_WHITE,0x2945); d.drawString("INV",159,105); d.drawString("WRAP",262,105);
  } else {
    d.fillRoundRect(8,50,72,34,6,0x2945); d.fillRoundRect(84,50,72,34,6,0x2945); d.fillRoundRect(160,50,72,34,6,0x2945); d.fillRoundRect(236,50,76,34,6,0x2945);
    d.fillRoundRect(8,88,72,34,6,0x2945); d.fillRoundRect(84,88,72,34,6,0x2945); d.fillRoundRect(160,88,72,34,6,0x2945); d.fillRoundRect(236,88,76,34,6,0x5AEB);
    d.setTextDatum(textdatum_t::middle_center); d.setTextColor(TFT_WHITE,0x2945);
    d.drawString("OFF-",44,67); d.drawString("OFF+",120,67); d.drawString("MIN-",196,67); d.drawString("MIN+",274,67);
    d.drawString("MAX-",44,105); d.drawString("MAX+",120,105); d.drawString("RSTL",196,105);
    d.setTextColor(TFT_WHITE,0x5AEB); d.drawString("SAVE",274,105);
  }
  d.setTextDatum(textdatum_t::top_left);
  d.setTextColor(C_WARN,C_BG); d.setCursor(8,126); d.print("GPIO35 candidato. Sem energizar rele.");
  staticDrawn_ = true;
}

void UiController::drawInfoStatic() {
  auto& d = displayGetDevice();
  d.fillScreen(C_BG);
  d.fillRect(0, 0, 320, 28, C_PANEL);
  d.setTextColor(TFT_WHITE, C_PANEL);
  d.setCursor(6, 8); d.print("ROTOR INFO / SAFETY");
  d.fillRoundRect(250, 4, 64, 20, 4, 0x4015);
  d.setTextDatum(textdatum_t::middle_center);
  d.drawString("BACK", 282, 14);
  d.setTextDatum(textdatum_t::top_left);
  staticDrawn_ = true;
}

void UiController::drawMainDynamic(uint32_t nowMs) {
  (void)nowMs;
  if (!rotor_) return;
  const auto& s = rotor_->state();
  auto& d = displayGetDevice();

  drawCompass(80, 104, 62, s.azimuthDeg, s.azimuthKnown);

  d.startWrite();
  d.fillRect(150, 36, 162, 136, C_BG);
  d.setTextDatum(textdatum_t::top_left);
  d.setTextSize(1);
  d.setTextColor(TFT_SILVER, C_BG); d.setCursor(150, 38); d.print("AZIMUTH");
  d.setTextColor(s.azimuthKnown ? C_ACCENT : TFT_DARKGREY, C_BG);
  d.setTextSize(3);
  d.setCursor(150, 54);
  if (s.azimuthKnown) d.printf("%03.0f", s.azimuthDeg);
  else d.print("---");
  d.setTextSize(1);
  d.setTextColor(TFT_WHITE, C_BG); d.setCursor(230, 64); d.print("deg");

  int y = 88;
  d.setTextColor(TFT_SILVER, C_BG); d.setCursor(150, y); d.print("POS_VALID: ");
  d.setTextColor(s.positionValid == PositionValidity::VALID ? C_OK : C_DANGER, C_BG); d.print(s.positionValid == PositionValidity::VALID ? "YES" : "NO"); y += 12;
  d.setTextColor(TFT_SILVER, C_BG); d.setCursor(150, y); d.print("MOTION_REQ: ");
  d.setTextColor(s.motionRequest == MotionRequest::NONE ? TFT_LIGHTGREY : C_WARN, C_BG); d.print(motionText(s.motionRequest)); y += 12;
  d.setTextColor(TFT_SILVER, C_BG); d.setCursor(150, y); d.print("RELAY_OUT: ");
  d.setTextColor(s.relayOutputEnabled == RelayOutputState::OUTPUT_ENABLED ? C_DANGER : C_OK, C_BG); d.print(s.relayOutputEnabled == RelayOutputState::OUTPUT_ENABLED ? "ENABLED" : "DISABLED"); y += 12;
  d.setTextColor(TFT_SILVER, C_BG); d.setCursor(150, y); d.print("HW/PWR: ");
  d.setTextColor((!s.hardwareValidated || !s.powerControlEnabled) ? C_OK : C_DANGER, C_BG); d.printf("%s/%s", s.hardwareValidated ? "1" : "0", s.powerControlEnabled ? "1" : "0"); y += 12;
  d.setTextColor(TFT_SILVER, C_BG); d.setCursor(150, y); d.print("FAULT: ");
  d.setTextColor(s.fault == RotorFault::NONE ? C_OK : C_WARN, C_BG); d.print(faultText(s.fault));
  d.endWrite();
}

void UiController::drawSetupDynamic(uint32_t nowMs) {
  (void)nowMs;
  auto& d = displayGetDevice();
  d.fillRect(0,140,320,100,C_BG);
  d.setTextColor(TFT_WHITE,C_BG);
  if (rotor_) {
    const auto& s = rotor_->state();
    d.setCursor(8,142); d.printf("ADC raw=%u filt=%.0f az=%s", s.adcRaw, s.adcFiltered, s.azimuthKnown ? String(s.azimuthDeg,1).c_str() : "---");
    d.setCursor(8,156); d.printf("cal=%s inv=%s wrap=%s off=%.1f", s.calibration.calibrated?"YES":"NO", s.calibration.invertDirection?"YES":"NO", s.calibration.wrapEnabled?"YES":"NO", s.calibration.offsetDeg);
    d.setCursor(8,170); d.printf("lim=%.0f..%.0f hw=%s pwr=%s fault=%s", s.calibration.minLimitDeg, s.calibration.maxLimitDeg, s.hardwareValidated?"1":"0", s.powerControlEnabled?"1":"0", faultText(s.fault));
  }
  if (cal_) { d.setCursor(8,184); d.print(cal_->status()); }
  if (cfg_) { d.setCursor(8,198); d.printf("wifi=%s ssid=%s", cfg_->wifiConfigured?"YES":"NO", cfg_->wifiSsid); }
  d.setCursor(8,212); d.setTextColor(TFT_DARKGREY,C_BG); d.print(setupPage_==0 ? "LIM: ajustar offset/limites. Web para Wi-Fi." : "CAL: capturar/salvar. Touch cal via web.");
}

void UiController::drawInfoDynamic(uint32_t nowMs) {
  (void)nowMs;
  if (!rotor_) return;
  const auto& s = rotor_->state();
  auto& d = displayGetDevice();
  d.fillRect(0, 32, 320, 208, C_BG);
  d.setTextColor(TFT_WHITE, C_BG);
  int y = 40;
  d.setCursor(8, y); d.printf("ADC raw=%u filt=%.1f mv=%lu", s.adcRaw, s.adcFiltered, (unsigned long)s.adcMillivolts); y += 14;
  d.setCursor(8, y); d.printf("Azimuth=%s%.1f valid=%s", s.azimuthKnown ? "" : "?", s.azimuthDeg, s.positionValid==PositionValidity::VALID?"YES":"NO"); y += 14;
  d.setCursor(8, y); d.printf("Motion=%s RelayOut=%s Dir=%s", motionText(s.motionRequest), s.relayOutputEnabled==RelayOutputState::OUTPUT_ENABLED?"EN":"DIS", s.relayDirection==RelayDirection::CW?"CW":s.relayDirection==RelayDirection::CCW?"CCW":"NONE"); y += 14;
  d.setCursor(8, y); d.printf("HW validated=%s PowerEnabled=%s", s.hardwareValidated?"YES":"NO", s.powerControlEnabled?"YES":"NO"); y += 14;
  d.setCursor(8, y); d.printf("Calibrated=%s ver=%lu", s.calibration.calibrated?"YES":"NO", (unsigned long)s.calibration.version); y += 14;
  d.setCursor(8, y); d.printf("Limits %.0f..%.0f wrap=%s", s.calibration.minLimitDeg, s.calibration.maxLimitDeg, s.calibration.wrapEnabled?"Y":"N"); y += 14;
  d.setCursor(8, y); d.printf("Fault=%s", faultText(s.fault)); y += 18;
  d.setTextColor(C_WARN, C_BG);
  d.setCursor(8, y); d.print("GPIO35 ADC is CANDIDATE ONLY."); y += 14;
  d.setCursor(8, y); d.print("No relay energize until physical validation."); y += 14;
  d.setCursor(8, y); d.print("Touch top-right BACK to return.");
}

void UiController::handleTouch(uint32_t nowMs) {
  if (!rotor_) return;
  if (nowMs - lastTouchMs_ < 30) return;
  lastTouchMs_ = nowMs;
  auto tp = touchRead();
  if (tp.touched) {
    if (!wasTouched_) {
      if (screen_ == Screen::MAIN) {
        if (hit(tp.x, tp.y, 8, 184, 96, 48)) { touchMotion_ = MotionRequest::CCW; rotor_->requestMotion(MotionRequest::CCW); }
        else if (hit(tp.x, tp.y, 216, 184, 96, 48)) { touchMotion_ = MotionRequest::CW; rotor_->requestMotion(MotionRequest::CW); }
        else if (hit(tp.x, tp.y, 112, 184, 96, 48)) { touchMotion_ = MotionRequest::STOP; rotor_->requestStop(); }
        else if (hit(tp.x, tp.y, 250, 4, 64, 20)) { screen_ = Screen::INFO; staticDrawn_ = false; }
        else if (hit(tp.x, tp.y, 0, 0, 80, 28)) { screen_ = Screen::SETUP; staticDrawn_ = false; }
      } else if (screen_ == Screen::INFO) {
        if (hit(tp.x, tp.y, 250, 4, 64, 20)) { screen_ = Screen::MAIN; staticDrawn_ = false; }
      } else if (screen_ == Screen::SETUP) {
        if (hit(tp.x, tp.y, 250, 4, 64, 20)) { screen_ = Screen::MAIN; staticDrawn_ = false; }
        else if (hit(tp.x, tp.y, 186, 4, 58, 20)) { setupPage_ = setupPage_ == 0 ? 1 : 0; staticDrawn_ = false; }
        else if (setupPage_ == 0) {
          if (hit(tp.x, tp.y, 8,50,98,34) && cal_) cal_->captureNorth();
          else if (hit(tp.x, tp.y, 110,50,98,34) && cal_) cal_->captureEnd();
          else if (hit(tp.x, tp.y, 212,50,100,34) && cal_) cal_->save();
          else if (hit(tp.x, tp.y, 8,88,98,34) && cal_) cal_->clearCalibration(true);
          else if (hit(tp.x, tp.y, 110,88,98,34) && rotor_ && cfg_) { cfg_->calibration.invertDirection = !cfg_->calibration.invertDirection; rotor_->setCalibration(cfg_->calibration, true); }
          else if (hit(tp.x, tp.y, 212,88,100,34) && rotor_ && cfg_) { cfg_->calibration.wrapEnabled = !cfg_->calibration.wrapEnabled; rotor_->setCalibration(cfg_->calibration, true); }
        } else {
          auto clampDeg = [](float v){ while(v<0) v+=360; while(v>=360) v-=360; return v; };
          if (rotor_ && cfg_) {
            auto c = cfg_->calibration;
            bool changed = true;
            if (hit(tp.x,tp.y,8,50,72,34)) c.offsetDeg = clampDeg(c.offsetDeg - 1.0f);
            else if (hit(tp.x,tp.y,84,50,72,34)) c.offsetDeg = clampDeg(c.offsetDeg + 1.0f);
            else if (hit(tp.x,tp.y,160,50,72,34)) c.minLimitDeg = clampDeg(c.minLimitDeg - 5.0f);
            else if (hit(tp.x,tp.y,236,50,76,34)) c.minLimitDeg = clampDeg(c.minLimitDeg + 5.0f);
            else if (hit(tp.x,tp.y,8,88,72,34)) c.maxLimitDeg = clampDeg(c.maxLimitDeg - 5.0f);
            else if (hit(tp.x,tp.y,84,88,72,34)) c.maxLimitDeg = clampDeg(c.maxLimitDeg + 5.0f);
            else if (hit(tp.x,tp.y,160,88,72,34)) { c.minLimitDeg = 0; c.maxLimitDeg = 359; c.wrapEnabled = false; }
            else if (hit(tp.x,tp.y,236,88,76,34)) { /* save */ }
            else changed = false;
            if (changed) {
              c.version = rotor_logic::kCalibrationVersion;
              rotor_->setCalibration(c, hit(tp.x,tp.y,236,88,76,34));
            }
          }
        }
      }
    } else {
      if (screen_ == Screen::MAIN && (touchMotion_ == MotionRequest::CW || touchMotion_ == MotionRequest::CCW)) {
        bool inCw = hit(tp.x, tp.y, 216, 184, 96, 48);
        bool inCcw = hit(tp.x, tp.y, 8, 184, 96, 48);
        if ((touchMotion_ == MotionRequest::CW && !inCw) || (touchMotion_ == MotionRequest::CCW && !inCcw)) {
          touchMotion_ = MotionRequest::STOP; rotor_->requestStop();
        } else {
          rotor_->requestMotion(touchMotion_);
        }
      }
    }
    wasTouched_ = true;
  } else {
    if (wasTouched_) {
      if (touchMotion_ == MotionRequest::CW || touchMotion_ == MotionRequest::CCW) rotor_->requestStop();
      touchMotion_ = MotionRequest::NONE;
    }
    wasTouched_ = false;
  }
}

void UiController::update(uint32_t nowMs) {
  if (!rotor_) return;
  handleTouch(nowMs);
  if (nowMs - lastDrawMs_ < 500) return; // reduce flicker
  lastDrawMs_ = nowMs;
  if (!staticDrawn_) {
    if (screen_ == Screen::MAIN) drawMainStatic();
    else if (screen_ == Screen::INFO) drawInfoStatic();
    else drawSetupStatic();
  }
  if (screen_ == Screen::MAIN) drawMainDynamic(nowMs);
  else if (screen_ == Screen::INFO) drawInfoDynamic(nowMs);
  else drawSetupDynamic(nowMs);
}