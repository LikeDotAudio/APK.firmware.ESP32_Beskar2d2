#include "telemetry_rows.h"
#include "bus_topics.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

struct Out {
  char *buf;
  size_t size;
  size_t len;
  bool overflow;
  void raw(const char *s, size_t n) {
    if (overflow || len + n >= size) { overflow = true; return; }
    memcpy(buf + len, s, n);
    len += n;
    buf[len] = '\0';
  }
  void raw(const char *s) { raw(s, strlen(s)); }
  // A JSON string, escaped: keys and values here are ours, but a text value
  // (an IP, a version) must never be able to break the document.
  void str(const char *s) {
    raw("\"");
    for (; *s; s++) {
      unsigned char c = (unsigned char)*s;
      if (c == '"' || c == '\\') { char e[2] = {'\\', (char)c}; raw(e, 2); }
      else if (c < 0x20) { char e[8]; snprintf(e, sizeof e, "\\u%04x", c); raw(e); }
      else raw((const char *)s, 1);
    }
    raw("\"");
  }
};

bool address_char(char c) {
  return isalnum((unsigned char)c) || c == '.' || c == '_' || c == ':' || c == '-';
}

} // namespace

bool format_iso8601(time_t t, char *out, size_t size) {
  if (!out || size < 21) { if (out && size) out[0] = '\0'; return false; }
  struct tm tm;
#if defined(_WIN32)
  gmtime_s(&tm, &t);
#else
  gmtime_r(&t, &tm);
#endif
  return strftime(out, size, "%Y-%m-%dT%H:%M:%SZ", &tm) == 20;
}

int format_telemetry_rows(char *out, size_t size, const char *node, const char *last_seen,
                          const TelemetryRow *rows, size_t count) {
  if (!out || size == 0) return -1;
  out[0] = '\0';
  Out o{out, size, 0, false};
  o.raw("[");
  for (size_t i = 0; i < count; i++) {
    const TelemetryRow &r = rows[i];
    if (i) o.raw(",");
    o.raw("{\"node\":"); o.str(node);
    o.raw(",\"key\":"); o.str(r.key);
    o.raw(",\"value\":");
    if (r.kind == ROW_NUMBER && isfinite(r.number)) {
      char n[40];
      snprintf(n, sizeof n, "%.*f", r.decimals, r.number);
      o.raw(n);
    } else if (r.kind == ROW_BOOL) {
      o.raw(r.flag ? "true" : "false");
    } else if (r.kind == ROW_STRING && r.text) {
      o.str(r.text);
    } else {
      o.raw("null");
    }
    if (r.unit) { o.raw(",\"unit\":"); o.str(r.unit); }
    if (r.quality) { o.raw(",\"quality\":"); o.str(r.quality); }
    o.raw(",\"last_seen\":"); o.str(last_seen);
    o.raw("}");
  }
  o.raw("]");
  if (o.overflow) { out[0] = '\0'; return -1; }
  return (int)o.len;
}

bool node_segment_from_mac(const char *mac, char *out, size_t size) {
  if (!out || size < 13) { if (out && size) out[0] = '\0'; return false; }
  out[0] = '\0';
  if (!mac || strlen(mac) != 17) return false;
  char tmp[13];
  for (int i = 0, j = 0; i < 17; i++) {
    if (i % 3 == 2) { if (mac[i] != ':') return false; continue; }
    if (!isxdigit((unsigned char)mac[i])) return false;
    tmp[j++] = (char)toupper((unsigned char)mac[i]);
  }
  tmp[12] = '\0';
  memcpy(out, tmp, 13);
  return true;
}

bool bus_topic(char *out, size_t size, const char *node, const char *module) {
  if (!out || size == 0) return false;
  out[0] = '\0';
  if (!node || !*node || !module || !*module) return false;
  for (const char *p = node; *p; p++) if (!address_char(*p)) return false;
  char prev = '/';
  for (const char *p = module; *p; p++) {
    if (*p == '/') { if (prev == '/') return false; }   // no empty segment
    else if (!address_char(*p)) return false;
    prev = *p;
  }
  if (prev == '/') return false;
  int n = snprintf(out, size, "%s/%s/%s", BUS_ROOT, node, module);
  if (n < 0 || (size_t)n >= size) { out[0] = '\0'; return false; }
  return true;
}
