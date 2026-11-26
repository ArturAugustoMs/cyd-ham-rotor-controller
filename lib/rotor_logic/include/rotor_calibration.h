#pragma once

#include "rotor_types.h"

namespace rotor_logic {

static constexpr uint32_t kCalibrationVersion = 1;
static constexpr uint16_t kAdcRawMin = 0;
static constexpr uint16_t kAdcRawMax = 4095;

RotorCalibration defaultCalibration();
bool isCalibrationValid(const RotorCalibration& c);
float normalizeDeg360(float deg);
float normalizeDeg180(float deg);

// Maps filtered ADC raw to azimuth degrees using calibration.
// Returns false when calibration is invalid or raw is outside safe bounds.
// Output is normalized to [0,360).
bool mapRawToAzimuth(const RotorCalibration& c, float rawFiltered, float& outAzimuthDeg);

// Checks whether target/position is within configured limits.
// Supports normal and wrap-around ranges when wrapEnabled is true.
bool isWithinLimits(const RotorCalibration& c, float azimuthDeg);

// Computes shortest signed error in degrees in range [-180,180].
float shortestAngularErrorDeg(float fromDeg, float toDeg);

// Determines if movement from current to target crosses the 0/359 boundary
// in the chosen direction under the shortest path model.
bool crossesZeroBoundary(float fromDeg, float toDeg, RelayDirection dir);

}  // namespace rotor_logic