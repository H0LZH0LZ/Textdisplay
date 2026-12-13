// Display-Treiber fuer das LILYGO T-Display-S3 (ESP32-S3, 1,9" IPS, ST7789, 170x320).
// Das Panel haengt an einem 8-Bit-Parallelbus (Intel 8080); die Uebertragung laeuft per
// DMA ueber den esp_lcd-Treiber des ESP-IDF. Betrieben wird es im Querformat (320x170).
//
// Pins, Takt, Offsets und Init-Befehle wie im offiziellen LILYGO-Beispiel
// (github.com/Xinyuan-LilyGO/T-Display-S3, examples/factory und lv_demos).
#pragma once
#include <Arduino.h>
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"

#define BOARD_NAME "LILYGO T-Display-S3"

#define LCD_PIN_D0     39
#define LCD_PIN_D1     40
#define LCD_PIN_D2     41
#define LCD_PIN_D3     42
#define LCD_PIN_D4     45
#define LCD_PIN_D5     46
#define LCD_PIN_D6     47
#define LCD_PIN_D7     48
#define LCD_PIN_WR      8
#define LCD_PIN_RD      9
#define LCD_PIN_DC      7
#define LCD_PIN_CS      6
#define LCD_PIN_RST     5
#define LCD_PIN_BL     38
#define LCD_PIN_POWER  15     // Versorgung fuer Display (noetig bei Akkubetrieb)

#define LCD_W 320
#define CHARS_MAX 8     // hoechstens so viele Zeichen je Zeile
#define LCD_H 170
#define LCD_PIXEL_CLOCK_HZ (16 * 1000 * 1000)

class Display {
public:
  void begin() {
    pinMode(LCD_PIN_POWER, OUTPUT);
    digitalWrite(LCD_PIN_POWER, HIGH);
    pinMode(LCD_PIN_RD, OUTPUT);
    digitalWrite(LCD_PIN_RD, HIGH);
    pinMode(LCD_PIN_BL, OUTPUT);
    digitalWrite(LCD_PIN_BL, LOW);

    esp_lcd_i80_bus_handle_t bus = nullptr;
    esp_lcd_i80_bus_config_t busCfg = {};
    busCfg.dc_gpio_num = (gpio_num_t)LCD_PIN_DC;
    busCfg.wr_gpio_num = (gpio_num_t)LCD_PIN_WR;
    busCfg.clk_src = LCD_CLK_SRC_PLL160M;
    const int data[8] = {LCD_PIN_D0, LCD_PIN_D1, LCD_PIN_D2, LCD_PIN_D3,
                         LCD_PIN_D4, LCD_PIN_D5, LCD_PIN_D6, LCD_PIN_D7};
    for (int i = 0; i < 8; i++) busCfg.data_gpio_nums[i] = (gpio_num_t)data[i];
    busCfg.bus_width = 8;
    busCfg.max_transfer_bytes = LCD_W * LCD_H * 2;
    esp_lcd_new_i80_bus(&busCfg, &bus);

    esp_lcd_panel_io_i80_config_t ioCfg = {};
    ioCfg.cs_gpio_num = (gpio_num_t)LCD_PIN_CS;
    ioCfg.pclk_hz = LCD_PIXEL_CLOCK_HZ;
    ioCfg.trans_queue_depth = 10;
    ioCfg.on_color_trans_done = onDone;
    ioCfg.user_ctx = this;
    ioCfg.lcd_cmd_bits = 8;
    ioCfg.lcd_param_bits = 8;
    ioCfg.dc_levels.dc_idle_level = 0;
    ioCfg.dc_levels.dc_cmd_level = 0;
    ioCfg.dc_levels.dc_dummy_level = 0;
    ioCfg.dc_levels.dc_data_level = 1;
    esp_lcd_new_panel_io_i80(bus, &ioCfg, &io_);

    esp_lcd_panel_dev_config_t panelCfg = {};
    panelCfg.reset_gpio_num = (gpio_num_t)LCD_PIN_RST;
    panelCfg.bits_per_pixel = 16;
    esp_lcd_new_panel_st7789(io_, &panelCfg, &panel_);
    esp_lcd_panel_reset(panel_);
    esp_lcd_panel_init(panel_);
    esp_lcd_panel_invert_color(panel_, true);
    esp_lcd_panel_swap_xy(panel_, true);
    setOrientation(false);
    esp_lcd_panel_set_gap(panel_, 0, 35);

    // Zusaetzliche Init-Befehle fuer die aktuelle Panel-Version (LCD_MODULE_CMD_1)
    struct Cmd { uint8_t cmd; uint8_t data[14]; uint8_t len; };
    static const Cmd cmds[] = {
      {0x11, {0}, 0 | 0x80},
      {0x3A, {0x05}, 1},
      {0xB2, {0x0B, 0x0B, 0x00, 0x33, 0x33}, 5},
      {0xB7, {0x75}, 1},
      {0xBB, {0x28}, 1},
      {0xC0, {0x2C}, 1},
      {0xC2, {0x01}, 1},
      {0xC3, {0x1F}, 1},
      {0xC6, {0x13}, 1},
      {0xD0, {0xA7}, 1},
      {0xD0, {0xA4, 0xA1}, 2},
      {0xD6, {0xA1}, 1},
      {0xE0, {0xF0, 0x05, 0x0A, 0x06, 0x06, 0x03, 0x2B, 0x32, 0x43, 0x36, 0x11, 0x10, 0x2B, 0x32}, 14},
      {0xE1, {0xF0, 0x08, 0x0C, 0x0B, 0x09, 0x24, 0x2B, 0x22, 0x43, 0x38, 0x15, 0x16, 0x2F, 0x37}, 14},
    };
    for (const Cmd &c : cmds) {
      esp_lcd_panel_io_tx_param(io_, c.cmd, c.data, c.len & 0x7F);
      if (c.len & 0x80) delay(120);
    }
    esp_lcd_panel_disp_on_off(panel_, true);
  }

  // flip: Bild um 180 Grad drehen.
  void setOrientation(bool flip) {
    if (!panel_) return;
    esp_lcd_panel_mirror(panel_, flip, !flip);
  }

  // 0..255. Die Hintergrundbeleuchtung (AW9364) kennt 16 Stufen, die per Impulsfolge
  // eingestellt werden (Verfahren wie im LILYGO-Beispiel).
  void setBacklight(uint8_t value) {
    uint8_t lv = value == 0 ? 0 : max(1, (value * 16 + 127) / 255);
    if (lv == level_) return;
    if (lv == 0) { digitalWrite(LCD_PIN_BL, LOW); delay(3); level_ = 0; return; }
    if (level_ == 0) { digitalWrite(LCD_PIN_BL, HIGH); level_ = 16; delayMicroseconds(30); }
    int num = (16 + (16 - lv) - (16 - level_)) % 16;
    for (int i = 0; i < num; i++) { digitalWrite(LCD_PIN_BL, LOW); digitalWrite(LCD_PIN_BL, HIGH); }
    level_ = lv;
  }

  // Framebuffer: LCD_W*LCD_H Pixel RGB565, Big-Endian (Byte-getauscht). Wartet, bis die
  // Uebertragung fertig ist, damit der Puffer danach gefahrlos neu gezeichnet werden kann.
  void push(const uint16_t *fb) {
    done_ = false;
    esp_lcd_panel_draw_bitmap(panel_, 0, 0, LCD_W, LCD_H, fb);
    uint32_t t0 = millis();
    while (!done_ && millis() - t0 < 100) delay(1);
  }

private:
  static bool onDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *ctx) {
    static_cast<Display *>(ctx)->done_ = true;
    return false;
  }
  esp_lcd_panel_io_handle_t io_ = nullptr;
  esp_lcd_panel_handle_t panel_ = nullptr;
  volatile bool done_ = true;
  uint8_t level_ = 0;
};
