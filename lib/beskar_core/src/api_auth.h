#pragma once
// The token never crosses the wire (root ROAD-3534). A control request proves
// it holds API_TOKEN instead:
//
//   1. GET /nonce                  -> a fresh single-use nonce (32 hex chars)
//   2. POST <uri> with headers     X-Api-Nonce: <nonce>
//                                  X-Api-Mac:   hex HMAC-SHA256(API_TOKEN, nonce + "\n" + uri)
//
// `uri` is the request path with its query string exactly as sent
// (e.g. "/set_param?type=bldc_speed&value=150"). A nonce is good for one
// request within NONCE_TTL_MS, used or failed; a captured request therefore
// cannot be replayed, and a wrong MAC burns the nonce it guessed against.
// Everything here is pure (time and randomness are passed in), so
// `pio test -e native` covers it.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "api_token.h"
#include "hmac_sha256.h"

#define NONCE_HEX_LEN 32
#define NONCE_SLOTS 8
#define NONCE_TTL_MS 30000u
#define API_AUTH_MAX_URI 256

struct NonceSlot {
  char nonce[NONCE_HEX_LEN + 1];
  uint32_t issued_ms;
  bool live;
};

struct NonceTable {
  NonceSlot slot[NONCE_SLOTS];
};

static inline void nonce_table_init(NonceTable *t) { memset(t, 0, sizeof *t); }

// Store a nonce made from 16 random bytes and write its hex to `out`
// (NONCE_HEX_LEN + 1 chars). The slot reused is a free or expired one, else
// the oldest, so a flood of /nonce calls only ever holds NONCE_SLOTS.
static inline void nonce_issue(NonceTable *t, const uint8_t random16[16], uint32_t now_ms, char *out) {
  int pick = 0;
  uint32_t oldest_age = 0;
  for (int i = 0; i < NONCE_SLOTS; i++) {
    NonceSlot *s = &t->slot[i];
    uint32_t age = now_ms - s->issued_ms;
    if (!s->live || age > NONCE_TTL_MS) { pick = i; break; }
    if (age >= oldest_age) { oldest_age = age; pick = i; }
  }
  NonceSlot *s = &t->slot[pick];
  bytes_to_hex(random16, 16, s->nonce);
  s->issued_ms = now_ms;
  s->live = true;
  memcpy(out, s->nonce, NONCE_HEX_LEN + 1);
}

// Constant-time equality of two NUL-terminated strings of the same length.
static inline bool api_auth_equal(const char *a, const char *b, size_t n) {
  unsigned char diff = 0;
  for (size_t i = 0; i < n; i++) diff |= (unsigned char)(a[i] ^ b[i]);
  return diff == 0;
}

// The MAC the board expects, as lower-case hex (65 chars). False when the
// uri is too long to MAC.
static inline bool api_auth_expected_mac(const char *token, const char *nonce, const char *uri, char out[65]) {
  size_t ln = strlen(nonce), lu = strlen(uri);
  if (lu > API_AUTH_MAX_URI) return false;
  uint8_t msg[NONCE_HEX_LEN + 1 + API_AUTH_MAX_URI];
  if (ln > NONCE_HEX_LEN) return false;
  memcpy(msg, nonce, ln);
  msg[ln] = '\n';
  memcpy(msg + ln + 1, uri, lu);
  uint8_t mac[32];
  hmac_sha256((const uint8_t *)token, strlen(token), msg, ln + 1 + lu, nullptr, 0, mac);
  bytes_to_hex(mac, 32, out);
  return true;
}

// True only when the token is configured, `nonce` is live and unexpired, and
// `mac_hex` is HMAC(token, nonce "\n" uri). The nonce is spent either way.
static inline bool api_auth_ok(NonceTable *t, const char *token, const char *nonce,
                               const char *uri, const char *mac_hex, uint32_t now_ms) {
  if (!api_token_configured(token) || !nonce || !uri || !mac_hex) return false;
  if (strlen(nonce) != NONCE_HEX_LEN || strlen(mac_hex) != 64) return false;
  NonceSlot *found = nullptr;
  for (int i = 0; i < NONCE_SLOTS; i++) {
    NonceSlot *s = &t->slot[i];
    if (s->live && api_auth_equal(s->nonce, nonce, NONCE_HEX_LEN)) { found = s; break; }
  }
  if (!found) return false;
  bool fresh = (uint32_t)(now_ms - found->issued_ms) <= NONCE_TTL_MS;
  found->live = false;                      // single use, whatever happens next
  if (!fresh) return false;
  char want[65];
  if (!api_auth_expected_mac(token, nonce, uri, want)) return false;
  char given[65];
  for (int i = 0; i < 64; i++) {           // accept upper-case hex too
    char c = mac_hex[i];
    given[i] = (c >= 'A' && c <= 'F') ? (char)(c - 'A' + 'a') : c;
  }
  given[64] = '\0';
  return api_auth_equal(want, given, 64);
}
