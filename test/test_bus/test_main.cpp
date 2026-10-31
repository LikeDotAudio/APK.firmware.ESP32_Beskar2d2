// Host unit tests for the token check and the bus documents (lib/beskar_core):
// `pio test -e native` (run by ./check.sh).
#include <unity.h>
#include <math.h>
#include <string.h>
#include <string>
#include "api_token.h"
#include "bus_topics.h"
#include "telemetry_rows.h"

void setUp() {}
void tearDown() {}

// --- the API token ---

static void test_token_accepts_only_the_exact_token() {
  TEST_ASSERT_TRUE(api_token_ok("s3cret-token", "s3cret-token"));
  TEST_ASSERT_FALSE(api_token_ok("s3cret-token", "s3cret-tokeN"));
  TEST_ASSERT_FALSE(api_token_ok("s3cret-token", "s3cret-toke"));    // prefix
  TEST_ASSERT_FALSE(api_token_ok("s3cret-token", "s3cret-token2"));  // longer
  TEST_ASSERT_FALSE(api_token_ok("s3cret-token", ""));               // header absent
  TEST_ASSERT_FALSE(api_token_ok("s3cret-token", nullptr));
}

static void test_token_unconfigured_refuses_everything() {
  TEST_ASSERT_FALSE(api_token_configured(""));
  TEST_ASSERT_FALSE(api_token_configured(nullptr));
  TEST_ASSERT_FALSE(api_token_configured(API_TOKEN_PLACEHOLDER));
  TEST_ASSERT_TRUE(api_token_configured("s3cret-token"));
  TEST_ASSERT_FALSE(api_token_ok("", ""));                           // empty == empty is still no
  TEST_ASSERT_FALSE(api_token_ok(API_TOKEN_PLACEHOLDER, API_TOKEN_PLACEHOLDER));
}

// --- node id and topics ---

static void test_node_segment_from_mac() {
  char node[13];
  TEST_ASSERT_TRUE(node_segment_from_mac("a4:cf:12:0B:7e:99", node, sizeof node));
  TEST_ASSERT_EQUAL_STRING("A4CF120B7E99", node);
  TEST_ASSERT_FALSE(node_segment_from_mac("a4-cf-12-0b-7e-99", node, sizeof node));
  TEST_ASSERT_EQUAL_STRING("", node);
  TEST_ASSERT_FALSE(node_segment_from_mac("a4:cf:12:0b:7e", node, sizeof node));
  TEST_ASSERT_FALSE(node_segment_from_mac("g4:cf:12:0b:7e:99", node, sizeof node));
  char small[12];
  TEST_ASSERT_FALSE(node_segment_from_mac("a4:cf:12:0b:7e:99", small, sizeof small));
}

static void test_bus_topic_is_the_bareMetal_family() {
  char t[160];
  TEST_ASSERT_TRUE(bus_topic(t, sizeof t, "A4CF120B7E99", BUS_MODULE_VOLTAGE_CURRENT));
  TEST_ASSERT_EQUAL_STRING("APK.audio/System/BareMetal/ESP32/A4CF120B7E99/gpio/sensors/voltage_current", t);
  TEST_ASSERT_TRUE(bus_topic(t, sizeof t, "A4CF120B7E99", BUS_MODULE_HEARTBEAT));
  TEST_ASSERT_EQUAL_STRING("APK.audio/System/BareMetal/ESP32/A4CF120B7E99/identity/heartbeat", t);
}

static void test_bus_topic_refuses_what_the_grammar_refuses() {
  char t[160];
  TEST_ASSERT_FALSE(bus_topic(t, sizeof t, "rack a", "time/uptime"));   // space
  TEST_ASSERT_FALSE(bus_topic(t, sizeof t, "A4CF", "time/+"));          // wildcard
  TEST_ASSERT_FALSE(bus_topic(t, sizeof t, "A4CF", "time//uptime"));    // empty segment
  TEST_ASSERT_FALSE(bus_topic(t, sizeof t, "A4CF", "/time"));
  TEST_ASSERT_FALSE(bus_topic(t, sizeof t, "A4CF", "time/"));
  TEST_ASSERT_FALSE(bus_topic(t, sizeof t, "", "time/uptime"));
  char small[20];
  TEST_ASSERT_FALSE(bus_topic(small, sizeof small, "A4CF", "time/uptime"));
  TEST_ASSERT_EQUAL_STRING("", small);
}

// --- the BareMetalTelemetry rows ---

static void test_iso8601() {
  char iso[24];
  TEST_ASSERT_TRUE(format_iso8601((time_t)1793419506, iso, sizeof iso));
  TEST_ASSERT_EQUAL_STRING("2026-10-31T04:05:06Z", iso);  // python3: datetime.fromtimestamp(1793419506, utc)
  char small[20];
  TEST_ASSERT_FALSE(format_iso8601((time_t)0, small, sizeof small));
}

static void test_rows_are_the_contract_columns() {
  TelemetryRow rows[] = {
    row_number("bldc_voltage", 24.123, 2, "V"),
    row_bool("enabled", true),
    row_string("status", "online"),
    row_absent("front", "cm"),
  };
  char out[1024];
  int n = format_telemetry_rows(out, sizeof out, "A4CF120B7E99", "2026-10-31T03:25:06Z", rows, 4);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_EQUAL_STRING(
    "[{\"node\":\"A4CF120B7E99\",\"key\":\"bldc_voltage\",\"value\":24.12,\"unit\":\"V\",\"last_seen\":\"2026-10-31T03:25:06Z\"},"
    "{\"node\":\"A4CF120B7E99\",\"key\":\"enabled\",\"value\":true,\"last_seen\":\"2026-10-31T03:25:06Z\"},"
    "{\"node\":\"A4CF120B7E99\",\"key\":\"status\",\"value\":\"online\",\"last_seen\":\"2026-10-31T03:25:06Z\"},"
    "{\"node\":\"A4CF120B7E99\",\"key\":\"front\",\"value\":null,\"unit\":\"cm\",\"quality\":\"absent\",\"last_seen\":\"2026-10-31T03:25:06Z\"}]",
    out);
}

static void test_rows_nan_is_null_and_text_is_escaped() {
  TelemetryRow rows[] = { row_number("rpm", NAN, 0, "rpm"), row_string("ip", "a\"b\\c\n") };
  char out[512];
  TEST_ASSERT_TRUE(format_telemetry_rows(out, sizeof out, "N", "T", rows, 2) > 0);
  std::string j(out);
  TEST_ASSERT_TRUE(j.find("\"value\":null") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("\"value\":\"a\\\"b\\\\c\\u000a\"") != std::string::npos);
  TEST_ASSERT_TRUE(j.find("nan") == std::string::npos);
}

static void test_rows_empty_table_and_short_buffer() {
  char out[8];
  TEST_ASSERT_EQUAL_INT(2, format_telemetry_rows(out, sizeof out, "N", "T", nullptr, 0));
  TEST_ASSERT_EQUAL_STRING("[]", out);
  TelemetryRow r[] = { row_string("status", "online") };
  TEST_ASSERT_EQUAL_INT(-1, format_telemetry_rows(out, sizeof out, "N", "T", r, 1));
  TEST_ASSERT_EQUAL_STRING("", out);
}

static void test_will_row() {
  TelemetryRow will[] = { row_string("status", BUS_STATUS_OFFLINE) };
  will[0].quality = "last_will";
  char out[320];
  TEST_ASSERT_TRUE(format_telemetry_rows(out, sizeof out, "A4CF120B7E99", "2026-10-31T03:25:06Z", will, 1) > 0);
  TEST_ASSERT_EQUAL_STRING(
    "[{\"node\":\"A4CF120B7E99\",\"key\":\"status\",\"value\":\"offline\",\"quality\":\"last_will\",\"last_seen\":\"2026-10-31T03:25:06Z\"}]",
    out);
}

static void test_widest_table_fits_the_bus_buffer() {
  const char *keys[] = {"hbridge1_voltage", "hbridge1_current", "hbridge2_voltage", "hbridge2_current",
                        "bldc_voltage", "bldc_current", "supply_24v_voltage", "supply_24v_current"};
  TelemetryRow rows[8];
  for (int i = 0; i < 8; i++) { rows[i] = row_absent(keys[i], "V"); rows[i].kind = ROW_NUMBER; rows[i].number = -99999.99; rows[i].decimals = 2; }
  char out[BUS_DOC_MAX];
  TEST_ASSERT_TRUE(format_telemetry_rows(out, sizeof out, "A4CF120B7E99", "2026-10-31T03:25:06Z", rows, 8) > 0);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_token_accepts_only_the_exact_token);
  RUN_TEST(test_token_unconfigured_refuses_everything);
  RUN_TEST(test_node_segment_from_mac);
  RUN_TEST(test_bus_topic_is_the_bareMetal_family);
  RUN_TEST(test_bus_topic_refuses_what_the_grammar_refuses);
  RUN_TEST(test_iso8601);
  RUN_TEST(test_rows_are_the_contract_columns);
  RUN_TEST(test_rows_nan_is_null_and_text_is_escaped);
  RUN_TEST(test_rows_empty_table_and_short_buffer);
  RUN_TEST(test_will_row);
  RUN_TEST(test_widest_table_fits_the_bus_buffer);
  return UNITY_END();
}
