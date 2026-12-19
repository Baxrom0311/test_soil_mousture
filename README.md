# ESP32 Soil Moisture Bench Test

Minimal PlatformIO sketch for bringing up a capacitive soil-moisture sensor on an
ESP32 DevKit — read the raw ADC, check the dry/wet span, confirm the wiring before
it goes into a larger irrigation build.

[![PlatformIO](https://img.shields.io/badge/PlatformIO-esp32dev-FF7F00?logo=platformio&logoColor=white)](platformio.ini)
[![Arduino](https://img.shields.io/badge/framework-Arduino-00979D?logo=arduino&logoColor=white)](platformio.ini)
[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

## Build and run

```bash
pio run                 # build
pio run -t upload       # flash
pio device monitor       # 115200 baud
```

| Path | What |
|---|---|
| `src/main.cpp` | Sampling loop and serial output |
| `include/config.h` | Pin assignment and calibration bounds |
| `include/common.h` | Shared helpers |
| `platformio.ini` | `esp32dev`, Arduino framework, WiFiManager dependency |

## Calibrating

Capacitive sensors vary enough between units that the defaults in `config.h` are a
starting point, not a specification. Take a reading in dry air and a second with
the probe in water up to the marked line, then set those two numbers as the bounds —
the percentage is interpolated between them.

## License

Apache-2.0 — see [LICENSE](LICENSE).
