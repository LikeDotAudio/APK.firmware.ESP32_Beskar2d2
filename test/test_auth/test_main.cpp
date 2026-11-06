// Host unit tests for the control-route proof (lib/beskar_core api_auth.h,
// hmac_sha256.h, api_token.h): `pio test -e native` (run by ./check.sh).
#include <unity.h>
#include <string.h>
#include "api_auth.h"

void setUp() {}
void tearDown() {}

static void hex_of_hmac(const char *key, size_t klen, const char *msg, size_t mlen, char out[65]) {
  uint8_t mac[32];
  hmac_sha256((const uint8_t *)key, klen, (const uint8_t *)msg, mlen, nullptr, 0, mac);
  bytes_to_hex(mac, 32, out);
}

static void test_sha256_of_abc() {
  Sha256 s; uint8_t d[32]; char hex[65];
  sha256_init(&s); sha256_update(&s, (const uint8_t *)"abc", 3); sha256_final(&s, d);
  bytes_to_hex(d, 32, hex);
  TEST_ASSERT_EQUAL_STRING("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", hex);
}

static void test_sha256_over_a_block_boundary() {
  const char *m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  Sha256 s; uint8_t d[32]; char hex[65];
  sha256_init(&s); sha256_update(&s, (const uint8_t *)m, strlen(m)); sha256_final(&s, d);
  bytes_to_hex(d, 32, hex);
  TEST_ASSERT_EQUAL_STRING("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", hex);
}

static void test_hmac_rfc4231_case_2() {
  char hex[65];
  hex_of_hmac("Jefe", 4, "what do ya want for nothing?", 28, hex);
  TEST_ASSERT_EQUAL_STRING("5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", hex);
}

static void test_hmac_rfc4231_case_6_long_key() {
  char key[131]; memset(key, 0xaa, sizeof key);
  const char *m = "Test Using Larger Than Block-Size Key - Hash Key First";
  char hex[65];
  hex_of_hmac(key, sizeof key, m, strlen(m), hex);
  TEST_ASSERT_EQUAL_STRING("60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54", hex);
}

static const uint8_t R[16] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                              0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
static const char *URI = "/set_param?type=bldc_speed&value=150";
// python3: hmac.new(b'bench-secret', b'0011…eeff\n' + URI, sha256) — also the
// vector the page's JavaScript is checked against.
static const char *MAC = "1133fe5f43752b0b4099a1464fcfefd1a09684849a29d5c5ae4da90af4448cdb";

static void test_a_good_proof_is_accepted_once() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1];
  nonce_issue(&t, R, 1000, n);
  TEST_ASSERT_EQUAL_STRING("00112233445566778899aabbccddeeff", n);
  TEST_ASSERT_TRUE(api_auth_ok(&t, "bench-secret", n, URI, MAC, 2000));
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", n, URI, MAC, 2001));   // replay
}

static void test_upper_case_mac_is_the_same_mac() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1]; nonce_issue(&t, R, 0, n);
  char up[65]; for (int i = 0; i < 65; i++) up[i] = (MAC[i] >= 'a' && MAC[i] <= 'f') ? MAC[i] - 32 : MAC[i];
  TEST_ASSERT_TRUE(api_auth_ok(&t, "bench-secret", n, URI, up, 10));
}

static void test_a_wrong_mac_burns_the_nonce() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1]; nonce_issue(&t, R, 0, n);
  char bad[65]; strcpy(bad, MAC); bad[0] = '2';
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", n, URI, bad, 10));
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", n, URI, MAC, 11));
}

static void test_another_uri_or_token_fails() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1];
  nonce_issue(&t, R, 0, n);
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", n, "/emergency_stop", MAC, 10));
  nonce_issue(&t, R, 0, n);
  TEST_ASSERT_FALSE(api_auth_ok(&t, "other-secret", n, URI, MAC, 10));
}

static void test_an_expired_nonce_fails() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1]; nonce_issue(&t, R, 0, n);
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", n, URI, MAC, NONCE_TTL_MS + 1));
}

static void test_an_unconfigured_token_refuses_everything() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1]; nonce_issue(&t, R, 0, n);
  TEST_ASSERT_FALSE(api_auth_ok(&t, API_TOKEN_PLACEHOLDER, n, URI, MAC, 1));
  TEST_ASSERT_FALSE(api_auth_ok(&t, "", n, URI, MAC, 1));
}

static void test_unknown_or_malformed_inputs_fail() {
  NonceTable t; nonce_table_init(&t);
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", "00112233445566778899aabbccddeeff", URI, MAC, 1));
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", "short", URI, MAC, 1));
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", nullptr, URI, MAC, 1));
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", "00112233445566778899aabbccddeeff", URI, "abc", 1));
}

static void test_a_flood_of_nonces_holds_only_the_slots() {
  NonceTable t; nonce_table_init(&t);
  char first[NONCE_HEX_LEN + 1], n[NONCE_HEX_LEN + 1];
  uint8_t r[16] = {0};
  nonce_issue(&t, R, 0, first);
  for (int i = 1; i <= NONCE_SLOTS; i++) { r[0] = (uint8_t)i; nonce_issue(&t, r, (uint32_t)i, n); }
  // the oldest (first) was evicted by the ninth issue
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", first, URI, MAC, 20));
}

static void test_a_long_uri_is_refused_not_overrun() {
  NonceTable t; nonce_table_init(&t);
  char n[NONCE_HEX_LEN + 1]; nonce_issue(&t, R, 0, n);
  char uri[API_AUTH_MAX_URI + 2]; memset(uri, 'a', sizeof uri - 1); uri[sizeof uri - 1] = '\0';
  TEST_ASSERT_FALSE(api_auth_ok(&t, "bench-secret", n, uri, MAC, 1));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_sha256_of_abc);
  RUN_TEST(test_sha256_over_a_block_boundary);
  RUN_TEST(test_hmac_rfc4231_case_2);
  RUN_TEST(test_hmac_rfc4231_case_6_long_key);
  RUN_TEST(test_a_good_proof_is_accepted_once);
  RUN_TEST(test_upper_case_mac_is_the_same_mac);
  RUN_TEST(test_a_wrong_mac_burns_the_nonce);
  RUN_TEST(test_another_uri_or_token_fails);
  RUN_TEST(test_an_expired_nonce_fails);
  RUN_TEST(test_an_unconfigured_token_refuses_everything);
  RUN_TEST(test_unknown_or_malformed_inputs_fail);
  RUN_TEST(test_a_flood_of_nonces_holds_only_the_slots);
  RUN_TEST(test_a_long_uri_is_refused_not_overrun);
  return UNITY_END();
}
