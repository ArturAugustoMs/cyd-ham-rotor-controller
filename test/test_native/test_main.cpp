#include <unity.h>

void test_calibration_valid_and_map();
void test_calibration_invalid();
void test_limits_normal_and_wrap();
void test_boundary_359_0();
void test_safety_reversal_delay();
void test_safety_motion_request_does_not_energize_when_not_validated();

void setUp() {}
void tearDown() {}

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_calibration_valid_and_map);
  RUN_TEST(test_calibration_invalid);
  RUN_TEST(test_limits_normal_and_wrap);
  RUN_TEST(test_boundary_359_0);
  RUN_TEST(test_safety_reversal_delay);
  RUN_TEST(test_safety_motion_request_does_not_energize_when_not_validated);
  return UNITY_END();
}