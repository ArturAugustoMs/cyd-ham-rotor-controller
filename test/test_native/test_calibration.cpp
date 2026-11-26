#include <unity.h>
#include "rotor_calibration.h"

using namespace rotor_logic;

void test_calibration_valid_and_map() {
  RotorCalibration c = defaultCalibration();
  c.calibrated = true;
  c.rawNorth = 100;
  c.rawEnd = 4000;
  c.degNorth = 0.0f;
  c.degEnd = 360.0f; // map span; normalized to 0
  c.minLimitDeg = 0.0f;
  c.maxLimitDeg = 359.0f;

  TEST_ASSERT_TRUE(isCalibrationValid(c));

  float az = -1.0f;
  TEST_ASSERT_TRUE(mapRawToAzimuth(c, 100.0f, az));
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 0.0f, az);

  TEST_ASSERT_TRUE(mapRawToAzimuth(c, 2050.0f, az));
  TEST_ASSERT_TRUE(az > 170.0f && az < 190.0f);

  TEST_ASSERT_TRUE(mapRawToAzimuth(c, 4000.0f, az));
  // 360 normalized to 0
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 0.0f, az);
}

void test_calibration_invalid() {
  RotorCalibration c = defaultCalibration();
  c.calibrated = true;
  c.rawNorth = 1000;
  c.rawEnd = 1000; // invalid
  TEST_ASSERT_FALSE(isCalibrationValid(c));

  RotorCalibration c2 = defaultCalibration();
  c2.calibrated = true;
  c2.minLimitDeg = 100.0f;
  c2.maxLimitDeg = 10.0f;
  c2.wrapEnabled = false;
  TEST_ASSERT_FALSE(isCalibrationValid(c2));
}

void test_limits_normal_and_wrap() {
  RotorCalibration c = defaultCalibration();
  c.calibrated = true;
  c.minLimitDeg = 10.0f;
  c.maxLimitDeg = 350.0f;
  c.wrapEnabled = false;
  TEST_ASSERT_TRUE(isWithinLimits(c, 10.0f));
  TEST_ASSERT_TRUE(isWithinLimits(c, 180.0f));
  TEST_ASSERT_TRUE(isWithinLimits(c, 350.0f));
  TEST_ASSERT_FALSE(isWithinLimits(c, 355.0f));
  TEST_ASSERT_FALSE(isWithinLimits(c, 5.0f));

  RotorCalibration w = defaultCalibration();
  w.calibrated = true;
  w.minLimitDeg = 350.0f;
  w.maxLimitDeg = 10.0f;
  w.wrapEnabled = true;
  TEST_ASSERT_TRUE(isWithinLimits(w, 355.0f));
  TEST_ASSERT_TRUE(isWithinLimits(w, 0.0f));
  TEST_ASSERT_TRUE(isWithinLimits(w, 5.0f));
  TEST_ASSERT_FALSE(isWithinLimits(w, 180.0f));
}