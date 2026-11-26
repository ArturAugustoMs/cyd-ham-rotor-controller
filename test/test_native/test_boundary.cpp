#include <unity.h>
#include "rotor_calibration.h"

using namespace rotor_logic;

void test_boundary_359_0() {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, shortestAngularErrorDeg(359.0f, 0.0f));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -1.0f, shortestAngularErrorDeg(0.0f, 359.0f));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, shortestAngularErrorDeg(359.0f, 1.0f));

  TEST_ASSERT_TRUE(crossesZeroBoundary(359.0f, 1.0f, RelayDirection::CW));
  TEST_ASSERT_TRUE(crossesZeroBoundary(1.0f, 359.0f, RelayDirection::CCW));
  TEST_ASSERT_FALSE(crossesZeroBoundary(10.0f, 20.0f, RelayDirection::CW));
}