// Host unit tests for lib/beskar_core: `pio test -e native` (run by ./check.sh).
#include <unity.h>
#include <math.h>
#include <string.h>
#include <string>
#include "motor_logic.h"
#include "sensors_json.h"
#include "firmware_version.h"

void setUp() {}
void tearDown() {}

static void test_clamp_duty_passes_the_range_through() {
  TEST_ASSERT_EQUAL_INT(0, clamp_duty(0));
  TEST_ASSERT_EQUAL_INT(128, clamp_duty(128));
  TEST_ASSERT_EQUAL_INT(255, clamp_duty(255));
}

static void test_clamp_duty_clamps_outside_it() {
  TEST_ASSERT_EQUAL_INT(0, clamp_duty(-1));
  TEST_ASSERT_EQUAL_INT(0, clamp_duty(-100000));
  TEST_ASSERT_EQUAL_INT(255, clamp_duty(256));
  TEST_ASSERT_EQUAL_INT(255, clamp_duty(100000));
}

static void test_latch_starts_disabled_and_toggles_both_ways() {
  EnableLatch l;
  TEST_ASSERT_FALSE(l.enabled);
  TEST_ASSERT_TRUE(l.toggle());   // the bug was: toggle only ever enabled
  TEST_ASSERT_FALSE(l.toggle());
  TEST_ASSERT_TRUE(l.toggle());
}

static void test_latch_follows_set() {
  EnableLatch l;
  l.set(true);
  TEST_ASSERT_FALSE(l.toggle());  // emergency stop path: set(false) after enable
  l.set(true);
  l.set(false);
  TEST_ASSERT_TRUE(l.toggle());
}

static SensorData sample() {
  SensorData d;
  memset(&d, 0, sizeof d);
  d.frontProximityCm = 12.34f;
  d.accelX = -1.005f;
  d.power24vVoltage = 24.12f;
  d.power24vCurrent = 1.5f;
  d.hall_state_b = 1;
  d.bldc_rpm = 1234.4f;
  return d;
}

static std::string doc(const SensorData &d) {
  char buf[SENSORS_JSON_MAX];
  int n = format_sensors_json(buf, sizeof buf, d);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_EQUAL_INT(n, (int)strlen(buf));
  return std::string(buf);
}

static void test_json_opens_with_shape_version_and_firmware() {
  std::string j = doc(sample());
  std::string head = std::string("{\"v\":1,\"fw\":\"") + FW_VERSION + "\",";
  TEST_ASSERT_EQUAL_STRING(head.c_str(), j.substr(0, head.size()).c_str());
  TEST_ASSERT_EQUAL_CHAR('}', j.back());
}

static void test_json_carries_every_key_once() {
  const char *keys[] = {"v", "fw", "frontProximityCm", "rearProximityCm", "accelX", "accelY", "accelZ",
                        "gyroX", "gyroY", "gyroZ", "temperature", "hbridge1Voltage", "hbridge1Current",
                        "hbridge2Voltage", "hbridge2Current", "bldcVoltage", "bldcCurrent",
                        "power24vVoltage", "power24vCurrent", "hall_state_a", "hall_state_b",
                        "hall_state_c", "bldc_rpm"};
  std::string j = doc(sample());
  for (const char *k : keys) {
    std::string q = std::string("\"") + k + "\":";
    size_t at = j.find(q);
    TEST_ASSERT_TRUE_MESSAGE(at != std::string::npos, k);
    TEST_ASSERT_TRUE_MESSAGE(j.find(q, at + 1) == std::string::npos, k);
  }
}

static void test_json_formats_values() {
  std::string j = doc(sample());
  TEST_ASSERT_TRUE(j.find("\"frontProximityCm\":12.3,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"accelX\":-1.00,") != std::string::npos || j.find("\"accelX\":-1.01,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"power24vVoltage\":24.12,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"power24vCurrent\":1.50,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"hall_state_b\":1,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"bldc_rpm\":1234}") != std::string::npos);
}

static void test_json_writes_nan_as_null() {
  SensorData d = sample();
  d.rearProximityCm = NAN;
  d.temperature = INFINITY;
  std::string j = doc(d);
  TEST_ASSERT_TRUE(j.find("\"rearProximityCm\":null,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"temperature\":null,") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("nan") == std::string::npos);
}

static void test_json_refuses_a_short_buffer() {
  char small[16];
  TEST_ASSERT_EQUAL_INT(-1, format_sensors_json(small, sizeof small, sample()));
  TEST_ASSERT_EQUAL_STRING("", small);
}

static void test_json_fits_at_its_widest() {
  SensorData d;
  memset(&d, 0, sizeof d);
  d.frontProximityCm = d.rearProximityCm = -99999.9f;
  d.accelX = d.accelY = d.accelZ = d.gyroX = d.gyroY = d.gyroZ = -99999.99f;
  d.temperature = -99999.9f;
  d.hbridge1Voltage = d.hbridge1Current = d.hbridge2Voltage = d.hbridge2Current = -99999.99f;
  d.bldcVoltage = d.bldcCurrent = d.power24vVoltage = d.power24vCurrent = -99999.99f;
  d.hall_state_a = d.hall_state_b = d.hall_state_c = -2147483647;
  d.bldc_rpm = -9999999.0f;
  char buf[SENSORS_JSON_MAX];
  TEST_ASSERT_TRUE(format_sensors_json(buf, sizeof buf, d) > 0);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_clamp_duty_passes_the_range_through);
  RUN_TEST(test_clamp_duty_clamps_outside_it);
  RUN_TEST(test_latch_starts_disabled_and_toggles_both_ways);
  RUN_TEST(test_latch_follows_set);
  RUN_TEST(test_json_opens_with_shape_version_and_firmware);
  RUN_TEST(test_json_carries_every_key_once);
  RUN_TEST(test_json_formats_values);
  RUN_TEST(test_json_writes_nan_as_null);
  RUN_TEST(test_json_refuses_a_short_buffer);
  RUN_TEST(test_json_fits_at_its_widest);
  return UNITY_END();
}
