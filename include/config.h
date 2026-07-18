#pragma once
#include <Arduino.h>

// ─── Sensor Pin ───────────────────────────────────────────────────────────────
static constexpr uint8_t PIN_SOIL_SENSOR = 34;

// ─── ADC Kalibrasiya (12-bit: 0–4095) ────────────────────────────────────────
// Haqiqiy sensor bilan o'lchab kalibrasiya qiling!
static constexpr int SENSOR_DRY_VALUE = 1500;
static constexpr int SENSOR_WET_VALUE = 4095;

// ─── Vaqt intervallari (ms) ──────────────────────────────────────────────────
static constexpr unsigned long SEND_INTERVAL        = 5UL * 60UL * 1000UL;  // 5 daqiqa
static constexpr unsigned long WIFI_CHECK_INTERVAL  = 10UL * 1000UL;         // 10 sekund
static constexpr unsigned long SENSOR_READ_INTERVAL = 2UL * 1000UL;          // 2 sekund

// ─── Local Web Server ────────────────────────────────────────────────────────
static constexpr int LOCAL_SERVER_PORT = 80;

// ─── Qurilma identifikatori va versiya ───────────────────────────────────────
#ifndef DEVICE_ID
  #define DEVICE_ID "soil_001"
#endif
#ifndef FW_VERSION
  #define FW_VERSION "1.0.0"
#endif

// ─── WiFiManager AP sozlamalari ──────────────────────────────────────────────
// Birinchi ishga tushganda yoki WiFi topilmaganda shu AP ochiladi
#define WIFI_AP_NAME "SoilSensor-Setup"
#define WIFI_AP_PASS "12345678"

// ─── Default backend sozlamalari ─────────────────────────────────────────────
// platformio.ini build_flags orqali override qilish mumkin:
//   -DDEFAULT_SERVER_URL=\"https://app.urganchshahar.uz\"
//   -DDEFAULT_DEVICE_TOKEN=\"SENS_...\"
#ifndef DEFAULT_SERVER_URL
  #define DEFAULT_SERVER_URL "https://app.urganchshahar.uz"
#endif
#ifndef DEFAULT_DEVICE_TOKEN
  #define DEFAULT_DEVICE_TOKEN ""
#endif
#ifndef DEFAULT_TEST_MODE
  #define DEFAULT_TEST_MODE false
#endif
