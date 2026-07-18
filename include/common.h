#pragma once
/**
 * common.h — App framework (soil sensor uchun)
 *
 * WiFi (quick-connect + WiFiManager captive portal)
 * NVS config (server URL, device token, test_mode)
 * HTTP POST (X-Device-Token header + JSON body)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

// ─── Debug logging macro ──────────────────────────────────────────────────────
#if CORE_DEBUG_LEVEL > 0 || defined(APP_DEBUG)
  #define LOG_PRINT(x)       Serial.print(x)
  #define LOG_PRINTLN(x)     Serial.println(x)
  #define LOG_PRINTF(x, ...) Serial.printf(x, ##__VA_ARGS__)
#else
  #define LOG_PRINT(x)
  #define LOG_PRINTLN(x)
  #define LOG_PRINTF(x, ...)
#endif

// ═══════════════════════════════════════════════════════════════════════════════
// NVS Config
// ═══════════════════════════════════════════════════════════════════════════════
#define CFG_SERVER_LEN 100
#define CFG_TOKEN_LEN   64

struct AppConfig {
    char server_url[CFG_SERVER_LEN];
    char device_token[CFG_TOKEN_LEN];
    char provisioning_token[CFG_TOKEN_LEN];
    bool test_mode;
};

static AppConfig        g_cfg;
static Preferences      g_prefs;
static WiFiClientSecure g_secure_client;

// ─── URL ga qarab HTTPClient boshlash ────────────────────────────────────────
static bool http_begin_url(HTTPClient& http, const char* url) {
    if (strncmp(url, "https://", 8) == 0) {
        g_secure_client.setInsecure();
        return http.begin(g_secure_client, url);
    }
    return http.begin(url);
}

// ═══════════════════════════════════════════════════════════════════════════════
// Config: yuklash va saqlash
// ═══════════════════════════════════════════════════════════════════════════════
static void cfg_load() {
    // Compile-time default
    strncpy(g_cfg.server_url,          DEFAULT_SERVER_URL,   CFG_SERVER_LEN - 1);
    strncpy(g_cfg.device_token,        DEFAULT_DEVICE_TOKEN, CFG_TOKEN_LEN  - 1);
    g_cfg.provisioning_token[0] = '\0';
    g_cfg.test_mode = DEFAULT_TEST_MODE;

    // NVS dan yuklash (WiFiManager orqali saqlangan qiymatlar ustunlik qiladi)
    g_prefs.begin("app", true);
    g_prefs.getString("srv", g_cfg.server_url,         CFG_SERVER_LEN);
    g_prefs.getString("tok", g_cfg.device_token,       CFG_TOKEN_LEN);
    g_prefs.getString("prv", g_cfg.provisioning_token, CFG_TOKEN_LEN);
    g_cfg.test_mode = g_prefs.getBool("test", g_cfg.test_mode);
    g_prefs.end();

    // "http" prefiksi yo'q bo'lsa qo'shish
    if (strncmp(g_cfg.server_url, "http", 4) != 0) {
        char tmp[CFG_SERVER_LEN];
        strncpy(tmp, g_cfg.server_url, CFG_SERVER_LEN - 1);
        snprintf(g_cfg.server_url, CFG_SERVER_LEN, "http://%s", tmp);
    }
}

static bool cfg_parse_test_mode(const char* mode) {
    if (!mode) return false;
    return strcasecmp(mode, "test") == 0 ||
           strcmp(mode, "1")        == 0 ||
           strcasecmp(mode, "true") == 0;
}

static void cfg_save(const char* srv, const char* tok,
                     const char* mode, const char* prv) {
    if (srv && srv[0]) strncpy(g_cfg.server_url, srv, CFG_SERVER_LEN - 1);
    if (tok)           strncpy(g_cfg.device_token, tok, CFG_TOKEN_LEN - 1);
    if (prv)           strncpy(g_cfg.provisioning_token, prv, CFG_TOKEN_LEN - 1);
    g_cfg.test_mode = cfg_parse_test_mode(mode);

    g_prefs.begin("app", false);
    g_prefs.putString("srv", g_cfg.server_url);
    if (g_cfg.device_token[0])       g_prefs.putString("tok", g_cfg.device_token);
    else                              g_prefs.remove("tok");
    if (g_cfg.provisioning_token[0]) g_prefs.putString("prv", g_cfg.provisioning_token);
    else                              g_prefs.remove("prv");
    g_prefs.putBool("test", g_cfg.test_mode);
    g_prefs.end();
}

// ═══════════════════════════════════════════════════════════════════════════════
// WiFi
// ═══════════════════════════════════════════════════════════════════════════════

// WiFiManager captive portal orqali to'liq sozlash.
// Birinchi marta yoki WiFi topilmaganda avtomatik ochiladi (180 sek).
static void wifi_setup() {
    char info_html[400];
    snprintf(info_html, sizeof(info_html),
        "<p style='background:#1e293b;border:1px solid #334155;border-radius:8px;"
        "padding:10px;font-size:12px;color:#94a3b8;margin-bottom:8px'>"
        "<b style='color:#60a5fa'>Qurilma ID:</b> %s<br>"
        "<b style='color:#60a5fa'>MAC:</b> %s<br>"
        "<b style='color:#60a5fa'>Rejim:</b> %s<br>"
        "<small>Bu ma'lumotlarni dashboard da qurilmani topish uchun ishlating</small>"
        "</p>",
        DEVICE_ID,
        WiFi.macAddress().c_str(),
        g_cfg.test_mode ? "TEST" : "PRODUCTION"
    );

    WiFiManagerParameter p_info(info_html);
    WiFiManagerParameter p_srv("server",
        "Server manzili (masalan: https://app.urganchshahar.uz)",
        g_cfg.server_url, CFG_SERVER_LEN - 1);
    WiFiManagerParameter p_tok("token",
        "API token",
        g_cfg.device_token, CFG_TOKEN_LEN - 1);
    WiFiManagerParameter p_mode("mode",
        "Rejim: prod yoki test",
        g_cfg.test_mode ? "test" : "prod", 8);

    WiFiManager wm;
    wm.setTitle("Tuproq Namligi Sensori — Sozlash");
    wm.addParameter(&p_info);
    wm.addParameter(&p_srv);
    wm.addParameter(&p_tok);
    wm.addParameter(&p_mode);
    wm.setConnectTimeout(20);
    wm.setConfigPortalTimeout(180);
    wm.setSaveConfigCallback([&]() {
        cfg_save(p_srv.getValue(), p_tok.getValue(), p_mode.getValue(), "");
        LOG_PRINTF("[WiFi] Config saqlandi: %s (%s)\n",
                   g_cfg.server_url, g_cfg.test_mode ? "TEST" : "PROD");
    });
    wm.setCustomHeadElement(
        "<style>"
        "body{font-family:sans-serif;background:#0f172a;color:#e2e8f0}"
        ".wrap{background:#1e293b;border-radius:12px}"
        "input{background:#0f172a!important;color:#e2e8f0!important;"
              "border:1px solid #334155!important}"
        "button{background:#3b82f6!important}"
        "</style>"
    );

    wm.autoConnect(WIFI_AP_NAME, WIFI_AP_PASS);

    if (WiFi.status() == WL_CONNECTED) {
        WiFi.setSleep(false);
        LOG_PRINTF("[WiFi] Ulandi: %s (%d dBm)\n",
                   WiFi.localIP().toString().c_str(), WiFi.RSSI());
    } else {
        LOG_PRINTLN("[WiFi] Offline rejimda ishlamoqda");
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// Backend API: Sensor ma'lumoti yuborish
// POST /api/area/odor — JSON: device_id, token, humidity, raw_value, wifi_signal
// ═══════════════════════════════════════════════════════════════════════════════
static bool app_send_sensor(float humidity, int raw_value) {
    if (WiFi.status() != WL_CONNECTED) {
        LOG_PRINTLN("[API] WiFi yo'q — yuborilmadi");
        return false;
    }

    StaticJsonDocument<256> doc;
    doc["device_id"]   = DEVICE_ID;
    doc["token"]       = g_cfg.device_token;
    doc["humidity"]    = round(humidity * 10) / 10.0;
    doc["raw_value"]   = raw_value;
    doc["wifi_signal"] = WiFi.RSSI();
    if (g_cfg.test_mode) doc["test"] = true;

    String body;
    serializeJson(doc, body);

    char url[220];
    snprintf(url, sizeof(url), "%s/api/area/odor", g_cfg.server_url);

    HTTPClient http;
    if (!http_begin_url(http, url)) return false;
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Device-Token", g_cfg.device_token);
    http.setTimeout(10000);

    int code = http.POST(body);
    bool ok  = (code == 200 || code == 201);

    if (ok) {
        LOG_PRINTF("[API] Yuborildi: %.1f%% | HTTP %d\n", humidity, code);
    } else {
        LOG_PRINTF("[API] Xato: HTTP %d | %s\n", code, http.errorToString(code).c_str());
    }
    http.end();
    return ok;
}
