# Third-party components and data

The firmware binary (`pixel-fr-<version>.bin`) contains code from the following
projects, each under its own licence (the licence texts are in each project's
repository).

| Component | Version | Licence | Source |
|---|---|---|---|
| Arduino core for the ESP32 | 2.0.14 | LGPL-2.1 (core), Apache-2.0 (ESP-IDF 4.4.6) | https://github.com/espressif/arduino-esp32 |
| ESP32 HUB75 LED Matrix Panel DMA Display | 3.0.12 | MIT | https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA |
| Adafruit GFX Library (with its 5×7 font) | 1.13.0 | BSD | https://github.com/adafruit/Adafruit-GFX-Library |
| Adafruit BusIO (dependency of GFX) | 1.17.4 | MIT | https://github.com/adafruit/Adafruit_BusIO |
| ArduinoJson | 7.4.3 | MIT | https://arduinojson.org |
| AnimatedGIF | 2.2.0 | Apache-2.0 | https://github.com/bitbank2/AnimatedGIF |
| JPEGDEC | 1.8.5 | Apache-2.0 | https://github.com/bitbank2/JPEGDEC |

The complete source code of pixel-fr is published in this repository, so the
firmware can be rebuilt and relinked against modified versions of the
LGPL-licensed Arduino core.

## Online services used by the display

- **Weather and city search**: [Open-Meteo](https://open-meteo.com), data under
  [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Free API for
  non-commercial use.
- **Stock prices and exchange rates**: Yahoo Finance, through an unofficial
  endpoint. Not affiliated with Yahoo; for personal use; may stop working.
- **Time**: public NTP servers (`pool.ntp.org`, `time.google.com`, or the one you set).

## Data included in the source

- `fetes.h`: French name days (traditional French calendar), transcribed from
  monthly calendars published on calendriergratuit.fr.

## Trademarks

GeekMagic is a trademark of its owner. This project is not affiliated with,
endorsed or supported by GeekMagic; the name is only used to identify the
compatible hardware. No GeekMagic code or firmware is included.
