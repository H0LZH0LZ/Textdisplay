// Board-Auswahl: wird automatisch ueber den Chip bestimmt, fuer den kompiliert wird.
//   ESP32-S2 -> Waveshare ESP32-S2-LCD-0.96   (Standard, 160x80, ST7735S per SPI)
//   ESP32-S3 -> LILYGO T-Display-S3            (320x170, ST7789 per 8-Bit-Parallelbus)
// Beide Treiber stellen die Klasse "Display" mit begin(), setOrientation(), setBacklight()
// und push() sowie LCD_W, LCD_H und BOARD_NAME bereit.
#pragma once
#include <Arduino.h>

#if defined(CONFIG_IDF_TARGET_ESP32S3)
  #include "st7789_tdisplay_s3.h"
#elif defined(CONFIG_IDF_TARGET_ESP32S2)
  #include "st7735.h"
#else
  #error "Nicht unterstuetzter Chip: bitte ESP32-S2 (Waveshare) oder ESP32-S3 (LILYGO T-Display-S3) waehlen."
#endif
