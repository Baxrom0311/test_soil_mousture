/**
 * ESP32 — Tuproq Namligi IoT Monitoring Qurilmasi
 *
 * Fayl tuzilmasi:
 *   include/config.h  — Pin, ADC, timer, AP va server default sozlamalari
 *   include/common.h  — WiFiManager, NVS, HTTP, sensor yuborish
 *   src/main.cpp      — Sensor o'qish, local web server, setup, loop
 */

#include "common.h"
#include <WebServer.h>

// ─── Global holat ────────────────────────────────────────────────────────────
static int   g_raw      = 0;
static float g_humidity = 0.0f;

static unsigned long g_last_read   = 0;
static unsigned long g_last_send   = 0;
static unsigned long g_last_check  = 0;

static WebServer g_server(LOCAL_SERVER_PORT);
static bool      g_server_started = false;

// ═══════════════════════════════════════════════════════════════════════════════
// Sensor
// ═══════════════════════════════════════════════════════════════════════════════
static const char* sensor_status(float h) {
    if      (h < 20) return "Tuproq QURUQ - sug'orish kerak!";
    else if (h < 50) return "Tuproq NORMAL";
    else if (h < 80) return "Tuproq NAM";
    else             return "Tuproq JUDA NAM";
}

static void sensor_read() {
    g_raw      = analogRead(PIN_SOIL_SENSOR);
    g_humidity = constrain(
        (float)map(g_raw, SENSOR_DRY_VALUE, SENSOR_WET_VALUE, 0, 100),
        0.0f, 100.0f
    );
    LOG_PRINTF("[SENSOR] raw=%d  namlik=%.1f%%  holat=%s\n",
               g_raw, g_humidity, sensor_status(g_humidity));
}

// ═══════════════════════════════════════════════════════════════════════════════
// Local Web Server  — Android/browser uchun /data endpointi
// ═══════════════════════════════════════════════════════════════════════════════
static void handle_data() {
    g_server.sendHeader("Access-Control-Allow-Origin", "*");

    StaticJsonDocument<256> doc;
    doc["device_id"]   = DEVICE_ID;
    doc["humidity"]    = round(g_humidity * 10) / 10.0;
    doc["raw_value"]   = g_raw;
    doc["wifi_signal"] = WiFi.RSSI();
    doc["uptime_sec"]  = millis() / 1000;
    doc["status"]      = sensor_status(g_humidity);
    doc["test_mode"]   = g_cfg.test_mode;

    String json;
    serializeJson(doc, json);
    g_server.send(200, "application/json", json);
    LOG_PRINTF("[WEB] /data -> %s\n", json.c_str());
}

static void handle_not_found() {
    g_server.sendHeader("Access-Control-Allow-Origin", "*");
    StaticJsonDocument<96> doc;
    doc["error"] = "Topilmadi";
    doc["path"]  = g_server.uri();
    String json;
    serializeJson(doc, json);
    g_server.send(404, "application/json", json);
}

static void webserver_begin() {
    if (g_server_started) return;
    g_server.on("/data", HTTP_GET, handle_data);
    g_server.onNotFound(handle_not_found);
    g_server.begin();
    g_server_started = true;
    LOG_PRINTF("[WEB] http://%s/data\n", WiFi.localIP().toString().c_str());
}

// ═══════════════════════════════════════════════════════════════════════════════
// Setup
// ═══════════════════════════════════════════════════════════════════════════════
void setup() {
#if CORE_DEBUG_LEVEL > 0 || defined(APP_DEBUG)
    Serial.begin(115200);
    delay(300);
    LOG_PRINTLN("\n============================================================");
    LOG_PRINTLN("   ESP32 Tuproq Namligi IoT Monitoring — " FW_VERSION);
    LOG_PRINTLN("============================================================");
#endif

    // ADC sozlash
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    pinMode(PIN_SOIL_SENSOR, INPUT);

    // NVS dan config yuklash
    cfg_load();
    LOG_PRINTF("[CFG] Server: %s  |  Rejim: %s\n",
               g_cfg.server_url,
               g_cfg.test_mode ? "TEST" : "PRODUCTION");

    // WiFiManager: WiFi ga ulaning yoki captive portal ochiladi
    wifi_setup();

    if (WiFi.status() == WL_CONNECTED) {
        webserver_begin();
    }

    g_last_read  = millis();
    g_last_send  = millis();
    g_last_check = millis();

    LOG_PRINTLN("[SETUP] Monitoring boshlanmoqda...");
    LOG_PRINTLN("============================================================\n");
}

// ═══════════════════════════════════════════════════════════════════════════════
// Loop
// ═══════════════════════════════════════════════════════════════════════════════
void loop() {
    unsigned long now = millis();

    // Local web server so'rovlarini qayta ishlash
    if (WiFi.status() == WL_CONNECTED)
        g_server.handleClient();

    // Sensor o'qish (har SENSOR_READ_INTERVAL ms da)
    if (now - g_last_read >= SENSOR_READ_INTERVAL) {
        g_last_read = now;
        sensor_read();
    }

    // WiFi tekshirish + WebServer ni qayta ishga tushirish (agar uzilgan bo'lsa)
    if (now - g_last_check >= WIFI_CHECK_INTERVAL) {
        g_last_check = now;
        bool was_connected = (WiFi.status() == WL_CONNECTED);

        if (!was_connected) {
            LOG_PRINTLN("[WiFi] Ulanish uzilgan, qayta ulanishga harakat...");
            WiFi.reconnect();
            unsigned long t = millis();
            while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) delay(300);

            if (WiFi.status() == WL_CONNECTED) {
                LOG_PRINTF("[WiFi] Qayta ulandi: %s\n",
                           WiFi.localIP().toString().c_str());
                webserver_begin();
            }
        }

    }

    // Sensor ma'lumotini serverga yuborish (har SEND_INTERVAL ms da)
    if (now - g_last_send >= SEND_INTERVAL) {
        g_last_send = now;
        if (WiFi.status() == WL_CONNECTED) {
            app_send_sensor(g_humidity, g_raw);
        } else {
            LOG_PRINTLN("[API] WiFi yo'q — yuborilmadi");
        }
    }

    yield();
}
