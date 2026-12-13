// Minimaler ST7735S-Treiber fuer das Waveshare ESP32-S2-LCD-0.96 (80x160 IPS).
// Das Display wird im Querformat (160x80) betrieben; das Bild wird komplett
// in einem Framebuffer aufgebaut und dann in einem Rutsch per SPI uebertragen.
#pragma once
#include <Arduino.h>
#include <SPI.h>

// Pinbelegung, Offsets und MADCTL geprueft gegen Waveshare-Schaltplan und -Democode (LCD096.cpp)
#define BOARD_NAME "Waveshare ESP32-S2-LCD-0.96"

#define LCD_PIN_SCK   10
#define LCD_PIN_MOSI  11
#define LCD_PIN_CS     9
#define LCD_PIN_DC    18
#define LCD_PIN_RST   21
#define LCD_PIN_BL    45

#define LCD_W 160
#define LCD_H 80
#define CHARS_MAX 6     // hoechstens so viele Zeichen je Zeile (kleines Display; 6 = Uhrzeit mit Sekunden)

// Offsets im 132x162-RAM des Controllers (im Querformat vertauscht)
#define LCD_X_OFFSET 1
#define LCD_Y_OFFSET 26

#define BL_PWM_CHANNEL 0
#define BL_PWM_FREQ    5000

class Display {
public:
  void begin() {
    pinMode(LCD_PIN_CS, OUTPUT);
    pinMode(LCD_PIN_DC, OUTPUT);
    pinMode(LCD_PIN_RST, OUTPUT);
    digitalWrite(LCD_PIN_CS, HIGH);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(LCD_PIN_BL, BL_PWM_FREQ, 8);
#else
    ledcSetup(BL_PWM_CHANNEL, BL_PWM_FREQ, 8);
    ledcAttachPin(LCD_PIN_BL, BL_PWM_CHANNEL);
#endif
    setBacklight(0);

    SPI.begin(LCD_PIN_SCK, -1, LCD_PIN_MOSI, -1);

    digitalWrite(LCD_PIN_RST, HIGH); delay(10);
    digitalWrite(LCD_PIN_RST, LOW);  delay(20);
    digitalWrite(LCD_PIN_RST, HIGH); delay(120);

    command(0x01); delay(150);                 // SWRESET
    command(0x11); delay(255);                 // SLPOUT
    { const uint8_t d[] = {0x01, 0x2C, 0x2D}; command(0xB1, d, 3); }  // FRMCTR1
    { const uint8_t d[] = {0x01, 0x2C, 0x2D}; command(0xB2, d, 3); }  // FRMCTR2
    { const uint8_t d[] = {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D}; command(0xB3, d, 6); } // FRMCTR3
    { const uint8_t d[] = {0x07}; command(0xB4, d, 1); }              // INVCTR
    { const uint8_t d[] = {0xA2, 0x02, 0x84}; command(0xC0, d, 3); }  // PWCTR1
    { const uint8_t d[] = {0xC5}; command(0xC1, d, 1); }              // PWCTR2
    { const uint8_t d[] = {0x0A, 0x00}; command(0xC2, d, 2); }        // PWCTR3
    { const uint8_t d[] = {0x8A, 0x2A}; command(0xC3, d, 2); }        // PWCTR4
    { const uint8_t d[] = {0x8A, 0xEE}; command(0xC4, d, 2); }        // PWCTR5
    { const uint8_t d[] = {0x0E}; command(0xC5, d, 1); }              // VMCTR1
    command(0x21);                                                    // INVON (IPS-Panel)
    { const uint8_t d[] = {0x05}; command(0x3A, d, 1); }              // COLMOD 16 Bit
    { const uint8_t d[] = {0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D,
                           0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10};
      command(0xE0, d, 16); }                                         // Gamma +
    { const uint8_t d[] = {0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
                           0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10};
      command(0xE1, d, 16); }                                         // Gamma -
    setOrientation(false);
    command(0x13); delay(10);                  // NORON
    command(0x29); delay(100);                 // DISPON
  }

  // flip: Bild um 180 Grad drehen.
  void setOrientation(bool flip) {
    // Querformat: MV|MY bzw. MV|MX, 0x08 = BGR-Farbreihenfolge des Panels
    uint8_t madctl = (flip ? 0x60 : 0xA0) | 0x08;
    command(0x36, &madctl, 1);
  }

  // 0..255
  void setBacklight(uint8_t level) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(LCD_PIN_BL, level);
#else
    ledcWrite(BL_PWM_CHANNEL, level);
#endif
  }

  // Framebuffer: LCD_W*LCD_H Pixel RGB565, bereits Big-Endian (Byte-getauscht).
  void push(const uint16_t *fb) {
    SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    digitalWrite(LCD_PIN_CS, LOW);
    writeCmd(0x2A);                                       // CASET
    writeData16(LCD_X_OFFSET); writeData16(LCD_X_OFFSET + LCD_W - 1);
    writeCmd(0x2B);                                       // RASET
    writeData16(LCD_Y_OFFSET); writeData16(LCD_Y_OFFSET + LCD_H - 1);
    writeCmd(0x2C);                                       // RAMWR
    digitalWrite(LCD_PIN_DC, HIGH);
    SPI.writeBytes((const uint8_t *)fb, LCD_W * LCD_H * 2);
    digitalWrite(LCD_PIN_CS, HIGH);
    SPI.endTransaction();
  }

private:
  void command(uint8_t cmd, const uint8_t *data = nullptr, size_t len = 0) {
    SPI.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0));
    digitalWrite(LCD_PIN_CS, LOW);
    writeCmd(cmd);
    if (len) {
      digitalWrite(LCD_PIN_DC, HIGH);
      for (size_t i = 0; i < len; i++) SPI.transfer(data[i]);
    }
    digitalWrite(LCD_PIN_CS, HIGH);
    SPI.endTransaction();
  }
  void writeCmd(uint8_t c) {
    digitalWrite(LCD_PIN_DC, LOW);
    SPI.transfer(c);
    digitalWrite(LCD_PIN_DC, HIGH);
  }
  void writeData16(uint16_t v) {
    SPI.transfer(v >> 8);
    SPI.transfer(v & 0xFF);
  }
};
