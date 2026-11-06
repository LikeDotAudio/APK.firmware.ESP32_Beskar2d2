#pragma once
// Whether API_TOKEN (the gitignored secrets.h) is usable at all. The request
// check itself is api_auth_ok() in api_auth.h (nonce + HMAC, ROAD-3534);
// api_token_ok() is the plain comparison it no longer uses on the wire.
#include <stddef.h>
#include <string.h>

// The value include/secrets.h.example ships with. A board built with it still
// refuses every write: a token everybody can read in the repository is no token.
#define API_TOKEN_PLACEHOLDER "change-me"

// Is `expected` a token a request could be allowed with at all?
inline bool api_token_configured(const char *expected) {
  return expected != nullptr && expected[0] != '\0' && strcmp(expected, API_TOKEN_PLACEHOLDER) != 0;
}

// True only when the token is configured and `given` equals it. The comparison
// runs over the whole of both strings whatever they hold, so its time does not
// say how many leading characters were right.
inline bool api_token_ok(const char *expected, const char *given) {
  if (!api_token_configured(expected) || given == nullptr) return false;
  size_t le = strlen(expected), lg = strlen(given);
  size_t n = le > lg ? le : lg;
  unsigned char diff = (unsigned char)(le != lg);
  for (size_t i = 0; i < n; i++) {
    unsigned char a = i < le ? (unsigned char)expected[i] : 0;
    unsigned char b = i < lg ? (unsigned char)given[i] : 0;
    diff |= (unsigned char)(a ^ b);
  }
  return diff == 0;
}
