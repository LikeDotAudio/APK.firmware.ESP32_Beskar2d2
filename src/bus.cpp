/* The APK.audio bus — TELEMETRY ONLY. Control stays HTTP (src/webpage.cpp);
 * this file subscribes to nothing.
 *
 * Publishes, all RETAINED (the contracts' bareMetal family is retained state),
 * under APK.audio/System/BareMetal/ESP32/<MAC without colons>/ (lib/beskar_core/src/bus_topics.h):
 *   identity/heartbeat   status online, firmware, mac, ip — and the Last Will:
 *                        status offline, quality "last_will", so a board that
 *                        dies or drops off Wi-Fi announces it through the broker
 *   gpio/sensors/…, gpio/motors/bldc, time/uptime, network/wifi_station,
 *   diagnostics/heap_and_task_monitor
 *                        every TELEMETRY_INTERVAL_MS, BareMetalTelemetry rows
 *
 * Broker host, port and credentials come from include/secrets.h. MQTT_HOST ""
 * turns the bus off. Nothing is published until SNTP has set the clock,
 * because every row carries last_seen and a 1970 timestamp would be a lie.
 * Reconnects back off BUS_RETRY_MS; a connect attempt blocks the loop for at
 * most the socket timeout, which is why the retry is not tighter.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>
#include "common.h"
#include "bus_topics.h"
#include "telemetry_rows.h"
#include "secrets.h"

#ifndef MQTT_HOST
#error "include/secrets.h has no MQTT_HOST — copy the bus section from include/secrets.h.example (\"\" turns the bus off)"
#endif

static WiFiClient bus_socket;
static PubSubClient bus(bus_socket);
static char node_id[13] = "";
static char mac_text[18] = "";
static unsigned long last_attempt_ms = 0;
static unsigned long last_telemetry_ms = 0;
static bool attempted_once = false;
static bool clock_started = false;
static char doc[BUS_DOC_MAX];

static bool bus_enabled() { return MQTT_HOST[0] != '\0'; }

static bool clock_trusted(char *iso, size_t size) {
  time_t now = time(nullptr);
  if (now < CLOCK_TRUSTED_AFTER) return false;
  return format_iso8601(now, iso, size);
}

static bool publish_rows(const char *module, const TelemetryRow *rows, size_t count, const char *iso) {
  char topic[160];
  if (!bus_topic(topic, sizeof topic, node_id, module)) return false;
  if (format_telemetry_rows(doc, sizeof doc, node_id, iso, rows, count) < 0) {
    Serial.print("BUS: document too large for ");
    Serial.println(module);
    return false;
  }
  return bus.publish(topic, doc, true);
}

static void publish_heartbeat(const char *iso) {
  String ip = WiFi.localIP().toString();
  TelemetryRow rows[] = {
    row_string("status", BUS_STATUS_ONLINE),
    row_string("firmware", FW_VERSION),
    row_string("mac", mac_text),
    row_string("ip", ip.c_str()),
  };
  publish_rows(BUS_MODULE_HEARTBEAT, rows, sizeof rows / sizeof rows[0], iso);
}

static void publish_telemetry(const char *iso) {
  const SensorData &d = currentSensorData;
  const bool prox = are_proximity_sensors_initialized;
  const bool imu = is_accelerometer_initialized;
  const bool vc = are_voltage_current_sensors_initialized;

  TelemetryRow proximity[] = {
    prox ? row_number("front", d.frontProximityCm, 1, "cm") : row_absent("front", "cm"),
    prox ? row_number("rear", d.rearProximityCm, 1, "cm") : row_absent("rear", "cm"),
  };
  publish_rows(BUS_MODULE_PROXIMITY, proximity, 2, iso);

  TelemetryRow accel[] = {
    imu ? row_number("accel_x", d.accelX, 2, "m/s2") : row_absent("accel_x", "m/s2"),
    imu ? row_number("accel_y", d.accelY, 2, "m/s2") : row_absent("accel_y", "m/s2"),
    imu ? row_number("accel_z", d.accelZ, 2, "m/s2") : row_absent("accel_z", "m/s2"),
    imu ? row_number("gyro_x", d.gyroX, 2, "rad/s") : row_absent("gyro_x", "rad/s"),
    imu ? row_number("gyro_y", d.gyroY, 2, "rad/s") : row_absent("gyro_y", "rad/s"),
    imu ? row_number("gyro_z", d.gyroZ, 2, "rad/s") : row_absent("gyro_z", "rad/s"),
    imu ? row_number("temperature", d.temperature, 1, "C") : row_absent("temperature", "C"),
  };
  publish_rows(BUS_MODULE_ACCELEROMETER, accel, 7, iso);

  const bool hall = are_hall_sensors_initialized;
  TelemetryRow hallRows[] = {
    hall ? row_number("hall_a", d.hall_state_a, 0, nullptr) : row_absent("hall_a", nullptr),
    hall ? row_number("hall_b", d.hall_state_b, 0, nullptr) : row_absent("hall_b", nullptr),
    hall ? row_number("hall_c", d.hall_state_c, 0, nullptr) : row_absent("hall_c", nullptr),
    hall ? row_number("rpm", d.bldc_rpm, 0, "rpm") : row_absent("rpm", "rpm"),
  };
  publish_rows(BUS_MODULE_HALL, hallRows, 4, iso);

  TelemetryRow power[] = {
    vc ? row_number("hbridge1_voltage", d.hbridge1Voltage, 2, "V") : row_absent("hbridge1_voltage", "V"),
    vc ? row_number("hbridge1_current", d.hbridge1Current, 2, "A") : row_absent("hbridge1_current", "A"),
    vc ? row_number("hbridge2_voltage", d.hbridge2Voltage, 2, "V") : row_absent("hbridge2_voltage", "V"),
    vc ? row_number("hbridge2_current", d.hbridge2Current, 2, "A") : row_absent("hbridge2_current", "A"),
    vc ? row_number("bldc_voltage", d.bldcVoltage, 2, "V") : row_absent("bldc_voltage", "V"),
    vc ? row_number("bldc_current", d.bldcCurrent, 2, "A") : row_absent("bldc_current", "A"),
    vc ? row_number("supply_24v_voltage", d.power24vVoltage, 2, "V") : row_absent("supply_24v_voltage", "V"),
    vc ? row_number("supply_24v_current", d.power24vCurrent, 2, "A") : row_absent("supply_24v_current", "A"),
  };
  publish_rows(BUS_MODULE_VOLTAGE_CURRENT, power, 8, iso);

  TelemetryRow bldc[] = {
    is_bldc_motor_driver_initialized ? row_bool("enabled", is_bldc_motor_enabled()) : row_absent("enabled", nullptr),
  };
  publish_rows(BUS_MODULE_BLDC, bldc, 1, iso);

  TelemetryRow uptime[] = { row_number("uptime", millis() / 1000.0, 0, "s") };
  publish_rows(BUS_MODULE_UPTIME, uptime, 1, iso);

  TelemetryRow wifi[] = { row_number("rssi", WiFi.RSSI(), 0, "dBm") };
  publish_rows(BUS_MODULE_WIFI_STATION, wifi, 1, iso);

  TelemetryRow heap[] = {
    row_number("free_heap", ESP.getFreeHeap(), 0, "B"),
    row_number("min_free_heap", ESP.getMinFreeHeap(), 0, "B"),
  };
  publish_rows(BUS_MODULE_HEAP, heap, 2, iso);
}

static bool bus_connect(const char *iso) {
  char will_topic[160];
  static char will_doc[320];
  if (!bus_topic(will_topic, sizeof will_topic, node_id, BUS_MODULE_HEARTBEAT)) return false;
  // The Will is fixed at connect, so its last_seen is the connect time: the
  // last moment this board is known to have been alive.
  TelemetryRow will[] = { row_string("status", BUS_STATUS_OFFLINE) };
  will[0].quality = "last_will";
  if (format_telemetry_rows(will_doc, sizeof will_doc, node_id, iso, will, 1) < 0) return false;

  // The client id IS the node id, so one broker ACL line covers every board:
  //   pattern write APK.audio/System/BareMetal/ESP32/%c/#
  const char *client_id = node_id;
  const char *user = MQTT_USER[0] ? MQTT_USER : nullptr;
  const char *pass = MQTT_PASSWORD[0] ? MQTT_PASSWORD : nullptr;
  Serial.print("BUS: connecting to ");
  Serial.print(MQTT_HOST);
  Serial.print(" as ");
  Serial.println(client_id);
  if (!bus.connect(client_id, user, pass, will_topic, 1, true, will_doc, true)) {
    Serial.print("BUS: connect failed, state ");
    Serial.println(bus.state());
    return false;
  }
  Serial.println("BUS: connected.");
  publish_heartbeat(iso);
  publish_telemetry(iso);
  last_telemetry_ms = millis();
  return true;
}

void setup_bus() {
  if (!bus_enabled()) {
    Serial.println("BUS: MQTT_HOST is empty; the bus is off.");
    return;
  }
  String mac = WiFi.macAddress();
  strncpy(mac_text, mac.c_str(), sizeof mac_text - 1);
  if (!node_segment_from_mac(mac_text, node_id, sizeof node_id)) {
    Serial.print("BUS: cannot make a node id from MAC ");
    Serial.println(mac_text);
    return;
  }
  bus.setServer(MQTT_HOST, MQTT_PORT);
  bus.setBufferSize(BUS_DOC_MAX + 192);
  bus.setSocketTimeout(BUS_SOCKET_TIMEOUT_S);
  Serial.print("BUS: node ");
  Serial.println(node_id);
}

void handle_bus() {
  if (!bus_enabled() || node_id[0] == '\0') return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (!clock_started) {
    configTime(0, 0, NTP_SERVER);  // UTC; SNTP runs in the background
    clock_started = true;
  }
  char iso[24];
  if (!clock_trusted(iso, sizeof iso)) return;

  const unsigned long now = millis();
  if (!bus.connected()) {
    if (attempted_once && now - last_attempt_ms < BUS_RETRY_MS) return;
    attempted_once = true;
    last_attempt_ms = now;
    bus_connect(iso);
    return;
  }
  bus.loop();
  if (now - last_telemetry_ms >= TELEMETRY_INTERVAL_MS) {
    last_telemetry_ms = now;
    publish_heartbeat(iso);
    publish_telemetry(iso);
  }
}
