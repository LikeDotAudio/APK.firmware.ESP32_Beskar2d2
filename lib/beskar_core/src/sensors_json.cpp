// The GET /sensors document: the one place its keys are spelled.
// tools/check_sensors_contract.py reads the field_*() calls below and checks
// them against the keys the served page reads; test/test_core checks the shape.
#include "sensors_json.h"
#include "firmware_version.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

struct Writer {
  char *out;
  size_t size;
  size_t len;
  bool overflow;
  bool first;

  void raw(const char *s) {
    size_t n = strlen(s);
    if (overflow || len + n >= size) { overflow = true; return; }
    memcpy(out + len, s, n);
    len += n;
    out[len] = '\0';
  }
  void key(const char *k) {
    raw(first ? "\"" : ",\"");
    first = false;
    raw(k);
    raw("\":");
  }
};

void field_num(Writer &w, const char *k, float v, int decimals) {
  w.key(k);
  if (!isfinite(v)) { w.raw("null"); return; }
  char buf[32];
  snprintf(buf, sizeof buf, "%.*f", decimals, (double)v);
  w.raw(buf);
}

void field_int(Writer &w, const char *k, long v) {
  w.key(k);
  char buf[24];
  snprintf(buf, sizeof buf, "%ld", v);
  w.raw(buf);
}

void field_str(Writer &w, const char *k, const char *v) {
  w.key(k);
  w.raw("\"");
  w.raw(v); // only ever FW_VERSION: no characters that need escaping
  w.raw("\"");
}

} // namespace

int format_sensors_json(char *out, size_t size, const SensorData &d) {
  if (!out || size == 0) return -1;
  out[0] = '\0';
  Writer w{out, size, 0, false, true};
  w.raw("{");
  field_int(w, "v", SENSORS_JSON_VERSION);
  field_str(w, "fw", FW_VERSION);
  field_num(w, "frontProximityCm", d.frontProximityCm, 1);
  field_num(w, "rearProximityCm", d.rearProximityCm, 1);
  field_num(w, "accelX", d.accelX, 2);
  field_num(w, "accelY", d.accelY, 2);
  field_num(w, "accelZ", d.accelZ, 2);
  field_num(w, "gyroX", d.gyroX, 2);
  field_num(w, "gyroY", d.gyroY, 2);
  field_num(w, "gyroZ", d.gyroZ, 2);
  field_num(w, "temperature", d.temperature, 1);
  field_num(w, "hbridge1Voltage", d.hbridge1Voltage, 2);
  field_num(w, "hbridge1Current", d.hbridge1Current, 2);
  field_num(w, "hbridge2Voltage", d.hbridge2Voltage, 2);
  field_num(w, "hbridge2Current", d.hbridge2Current, 2);
  field_num(w, "bldcVoltage", d.bldcVoltage, 2);
  field_num(w, "bldcCurrent", d.bldcCurrent, 2);
  field_num(w, "power24vVoltage", d.power24vVoltage, 2);
  field_num(w, "power24vCurrent", d.power24vCurrent, 2);
  field_int(w, "hall_state_a", d.hall_state_a);
  field_int(w, "hall_state_b", d.hall_state_b);
  field_int(w, "hall_state_c", d.hall_state_c);
  field_num(w, "bldc_rpm", d.bldc_rpm, 0);
  w.raw("}");
  if (w.overflow) { out[0] = '\0'; return -1; }
  return (int)w.len;
}
