#include "rotor_calibration.h"

#include <math.h>

namespace rotor_logic {

RotorCalibration defaultCalibration() {
  RotorCalibration c;
  c.version = kCalibrationVersion;
  c.calibrated = false;
  c.rawNorth = 0;
  c.rawEnd = 4095;
  c.degNorth = 0.0f;
  c.degEnd = 359.0f;
  c.offsetDeg = 0.0f;
  c.invertDirection = false;
  c.minLimitDeg = 0.0f;
  c.maxLimitDeg = 359.0f;
  c.wrapEnabled = false;
  c.crc32 = 0;
  return c;
}

float normalizeDeg360(float deg) {
  float r = fmodf(deg, 360.0f);
  if (r < 0.0f) r += 360.0f;
  if (r >= 360.0f) r -= 360.0f;
  return r;
}

float normalizeDeg180(float deg) {
  float r = normalizeDeg360(deg);
  if (r > 180.0f) r -= 360.0f;
  return r;
}

bool isCalibrationValid(const RotorCalibration& c) {
  if (c.version != kCalibrationVersion) return false;
  if (c.rawNorth > kAdcRawMax || c.rawEnd > kAdcRawMax) return false;
  if (c.rawNorth == c.rawEnd) return false;
  if (!isfinite(c.degNorth) || !isfinite(c.degEnd) || !isfinite(c.offsetDeg)) return false;
  if (!isfinite(c.minLimitDeg) || !isfinite(c.maxLimitDeg)) return false;
  if (c.minLimitDeg < -720.0f || c.minLimitDeg > 720.0f) return false;
  if (c.maxLimitDeg < -720.0f || c.maxLimitDeg > 720.0f) return false;
  // For non-wrap ranges, min must be <= max.
  if (!c.wrapEnabled && c.minLimitDeg > c.maxLimitDeg) return false;
  return true;
}

bool mapRawToAzimuth(const RotorCalibration& c, float rawFiltered, float& outAzimuthDeg) {
  if (!c.calibrated || !isCalibrationValid(c)) return false;
  if (!isfinite(rawFiltered)) return false;
  if (rawFiltered < static_cast<float>(kAdcRawMin) || rawFiltered > static_cast<float>(kAdcRawMax)) return false;

  const float rawSpan = static_cast<float>(static_cast<int32_t>(c.rawEnd) - static_cast<int32_t>(c.rawNorth));
  if (fabsf(rawSpan) < 1.0f) return false;

  float t = (rawFiltered - static_cast<float>(c.rawNorth)) / rawSpan;
  // Allow small extrapolation? No: clamp to calibrated span for safety.
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;

  float deg = c.degNorth + t * (c.degEnd - c.degNorth);
  if (c.invertDirection) {
    deg = c.degNorth + c.degEnd - deg;
  }
  deg += c.offsetDeg;
  outAzimuthDeg = normalizeDeg360(deg);
  return true;
}

bool isWithinLimits(const RotorCalibration& c, float azimuthDeg) {
  if (!isCalibrationValid(c)) return false;
  const float a = normalizeDeg360(azimuthDeg);
  const float minD = normalizeDeg360(c.minLimitDeg);
  const float maxD = normalizeDeg360(c.maxLimitDeg);

  if (c.wrapEnabled) {
    // Wrap range example: min=350, max=10 means valid if a>=350 or a<=10.
    if (minD <= maxD) return a >= minD && a <= maxD;
    return (a >= minD) || (a <= maxD);
  }
  if (minD <= maxD) return a >= minD && a <= maxD;
  // Non-wrap but inverted min/max is invalid; treat as fail-safe.
  return false;
}

float shortestAngularErrorDeg(float fromDeg, float toDeg) {
  return normalizeDeg180(toDeg - fromDeg);
}

bool crossesZeroBoundary(float fromDeg, float toDeg, RelayDirection dir) {
  const float f = normalizeDeg360(fromDeg);
  const float t = normalizeDeg360(toDeg);
  if (dir == RelayDirection::CW) {
    // CW increases degrees, wraps at 360->0.
    return t < f && shortestAngularErrorDeg(f, t) > 0.0f;
  }
  if (dir == RelayDirection::CCW) {
    // CCW decreases degrees, wraps at 0->360.
    return t > f && shortestAngularErrorDeg(f, t) < 0.0f;
  }
  return false;
}

}  // namespace rotor_logic