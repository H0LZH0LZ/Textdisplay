# Textdisplay

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Firmware for the **Waveshare ESP32-S2-LCD-0.96** (ESP32-S2, 0.96″ IPS LCD 160×80, ST7735S, default)
and alternatively for the **LILYGO T-Display-S3** (ESP32-S3, 1.9″ IPS LCD 320×170, ST7789).
It shows a freely configurable text in the style of a **16-segment display**. The text is stored
permanently. If it is too long for the display, it scrolls through character by character without
pausing, like on a real segment display; after a configurable number of blanks (default 3) the text
starts again. Each step is briefly cross-faded (adjustable, can be switched off). As long as no text
has been saved, the display shows the Wi-Fi name and the address of the settings page.

Optionally the display shows **two rows** (both the same size, the same number of characters per row).
Each row then gets its own text (web page: fields “Row 1” and “Row 2”, console: `/text2` for the
lower row); if a row is too long, it scrolls on its own. The T-Display-S3 fits up to 8 characters
per row, the small display up to 6.

Instead of the text the display can also show the **time** (hours:minutes with a leading zero, blinking colon; with two
rows the date below; both centered; from 6 characters per row with seconds and the year, at 8 with a
four-digit year). With the language set to English it uses the 12-hour format with AM/PM and the
date as month/day/year (e.g. 08:05:30 PM and 12/13/2026). AM/PM is shown from 8 characters per row
(T-Display-S3); with fewer there is no room for it. With German it
uses the 24-hour format (20:05, 13.12.26). The time comes from the internet via
**NTP** as soon as a Wi-Fi network is entered. Without internet it is **taken from your phone or
browser** with one click and then keeps running in the display (time zone Germany, daylight saving
time automatic).

![Preview](vorschau.png)

**Try it without a device:** [demo in the browser](https://h0lzh0lz.github.io/esp32-textdisplay/demo/) with the real settings page and a simulated display.

> **Only want to change the text?** There is a simple step-by-step [guide](ANLEITUNG.md) (German)
> and a **quick guide for printing** (one A4 sheet, double-sided, with pictures): [docs/Anleitung-A4-EN.pdf](docs/Anleitung-A4-EN.pdf),
> in German: [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf).

## Operation

### Web page (recommended)
1. The display opens its own Wi-Fi hotspot:
   **SSID `Textdisplay`**, **without a password by default**.
   A password (at least 8 characters) can be set in the *Wi-Fi* section of the web page:
   untick “Hotspot without password (open)”, enter a password, then
   “Save Wi-Fi & restart”. Ticking the box again returns to the open
   hotspot. `/reset` in the console also restores the default (open).
2. Connect your phone. The settings page usually opens automatically (captive portal),
   otherwise open **http://192.168.4.1** in the browser.
3. There you can set the text, colors, character size, width, stroke thickness, slant, brightness,
   scroll speed, gap, cross-fade and rotation. In the *Clock* section you can switch on
   the clock and take the time from your phone. Changes take effect immediately and are
   saved automatically.
4. Optionally an existing Wi-Fi network (e.g. at home) can be entered in the *Wi-Fi* section. The display is then also
   reachable at **http://textdisplay.local** (or its IP address).

The settings page is available in German and English (menu **☰** at the top left: language, light/dark appearance and the sections, which collapse one by one or all at once); until you choose, it follows the language of your phone. At the top a live preview of the display stays in place while scrolling. Under **Help** in the menu the quick guide can be downloaded as a PDF; it is part of the firmware, so this also works without internet (when built with the Arduino IDE the link points to the project page).
The switch applies to the whole device: messages on the display (e.g. Wi-Fi info) and the serial console follow (in the console: `/lang de` or `/lang en`).

**BOOT button:**
- **press once:** rotate the text by 180° (stays saved)
- **press twice quickly (double click):** show the hotspot name, the password if set, and the IP addresses as scrolling text. Another double click hides the info again, otherwise it disappears after 30 seconds.
- **hold for 5 seconds:** reset the hotspot's Wi-Fi password (hotspot without password again).
  During the last 3 seconds the display counts down 3 – 2 – 1; releasing earlier cancels. The hotspot
  name and all other settings are kept.

### Serial console (USB, 115200 baud)
e.g. Arduino Serial Monitor or `pio device monitor`.

**Change the text:** simply type the text and press Enter, e.g. `Hello world`. It is shown and saved
immediately.

**Commands start with `/`**, e.g. `/brightness 50`. Commands are not case-sensitive.
An unknown command or an invalid value gives an error message, the text stays unchanged.
`/help` lists all commands.

| Input | Effect | Values | Default |
|---|---|---|---|
| `Hello world` | set the text (anything not starting with `/`) | max. 200 characters | – |
| `/text <text>` | set a text that itself starts with `/`; `/text` alone clears the text | max. 200 characters | – |
| `/text2 <text>` | text of the lower row (with `/rows 2`); `/text2` alone clears it | max. 200 characters | – |
| `/color <RRGGBB>` | segment color, e.g. `/color 2060FF` | hex color | `FF3010` |
| `/background <RRGGBB>` | background color | hex color | `000000` |
| `/ghost <n>` | brightness of unlit segments in % of the segment color (always follows the segment color), `0` = hidden | 0 – 30 | `6` |
| `/chars <n>` | characters per row (sets the font size; clock from 6: with seconds and year) | 3 – 6, T-Display-S3: 3 – 8 | `4` |
| `/rows <1\|2>` | one or two rows, both the same size, each with its own text; with the clock the date is shown below | 1 / 2 | `1` |
| `/width <n>` | character width in % of the height | 30 – 90 | `66` |
| `/thickness <n>` | stroke thickness in % of the height | 5 – 20 | `9` |
| `/slant <n>` | slant in % | 0 – 30 | `8` |
| `/brightness <n>` | brightness in % | 5 – 100 | `80` |
| `/speed <n>` | scroll speed in characters per second | 1 – 10 | `3` |
| `/gap <n>` | blanks before the scrolling text starts again | 0 – 10 | `3` |
| `/fade <n>` | cross-fade per scroll step in ms, `0` = off (at most half the step duration) | 0 – 500 | `150` |
| `/flip <0\|1>` | rotate the display by 180° | 0 / 1 | `1` |
| `/clock <0\|1>` | show the time instead of the text (with leading zero, e.g. `09:05`; from 6 characters with seconds) | 0 / 1 | `0` |
| `/time` | show the time and its source (internet, manual, not set) | | |
| `/time <HH:MM[:SS]>` | set the time by hand, e.g. `/time 14:30` | | |
| `/wifi <SSID> [password]` | connect to an existing Wi-Fi network, then restart; `/wifi` alone removes it | | – |
| `/hotspot <SSID> [password]` | set up the own hotspot, then restart; open without a password | password min. 8 characters | `Textdisplay`, open |
| `/lang <de\|en>` | language of the console and of messages on the display (e.g. Wi-Fi info); the settings page switches it along with its language | de / en | the language of the settings page when it is first opened, German until then |
| `/info` | show the current settings and network | | |
| `/defaults` | reset the look to defaults; text and Wi-Fi stay | | |
| `/reset` | factory reset (everything, including text and Wi-Fi), then restart | | |
| `/restart` | restart the controller | | |
| `/help` or `/?` | list all commands | | |

Numbers outside the range are set to the nearest allowed value. All changes are shown and saved
immediately.

**Which characters work?** The text is stored in capital letters (also Ä/Ö/Ü; ß becomes SS).
Letters, digits, space and
`! " # $ % & ' ( ) * + , - . / < = > ? [ \ ] ^ _ { | }` are shown.
- Umlauts are written as ae/oe/ue, ß as ss and € as EUR, because a 16-segment display has no dots
  above letters. For letters with an accent the accent is simply dropped (é → e).
- All other characters (e.g. emojis, `:` `;` `@` `~`) are **removed from the text**; double spaces
  created this way are merged.

## Flashing

In detail in **[FLASHEN.md](FLASHEN.md)** (German). In short:
- **Web browser** (Chrome/Edge): use the project page https://h0lzh0lz.github.io/esp32-textdisplay/
  (choose the board there). Or write the matching file from **Releases → latest** with the
  [Espressif web flasher](https://espressif.github.io/esptool-js/) at address `0x0`:
  `textdisplay.bin` for the Waveshare ESP32-S2-LCD-0.96 (default),
  `textdisplay-t-display-s3.bin` for the LILYGO T-Display-S3.
- **Arduino IDE:** download the ZIP (release `Textdisplay-Arduino.zip` or *Code → Download ZIP*),
  open `Textdisplay/Textdisplay.ino`, board **ESP32S2 Dev Module** or **LilyGo T-Display-S3**,
  *USB CDC On Boot*: **Enabled**. The matching display is detected automatically from the chip.
- **PlatformIO:** `pio run -e esp32s2-lcd -t upload` or `pio run -e t-display-s3 -t upload`

**When flashing for the first time:** hold **BOOT**, briefly press **RESET**, then release BOOT.
After flashing press **RESET** once (on the T-Display-S3 the button is called **RST**).

## Hardware / pins

**Waveshare ESP32-S2-LCD-0.96** (SPI):

| Signal | GPIO |
|---|---|
| LCD SCK | 10 |
| LCD MOSI | 11 |
| LCD CS | 9 |
| LCD DC | 18 |
| LCD RST | 21 |
| LCD backlight | 45 |
| BOOT button | 0 |

**LILYGO T-Display-S3** (8-bit parallel bus):

| Signal | GPIO |
|---|---|
| LCD D0 – D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| LCD WR / RD | 8 / 9 |
| LCD CS / DC / RST | 6 / 7 / 5 |
| LCD backlight | 38 |
| LCD power (power on) | 15 |
| BOOT button | 0 (the second button, GPIO 14, is not used) |

## Project structure
- `Textdisplay/Textdisplay.ino`: main program (Wi-Fi, web server, console, scrolling text)
- `Textdisplay/seg16.h`: 16-segment character set and renderer with anti-aliasing
- `Textdisplay/display.h`: picks the display driver matching the chip (ESP32-S2 or ESP32-S3)
- `Textdisplay/st7735.h`: lean driver for the Waveshare display (no external libraries)
- `Textdisplay/st7789_tdisplay_s3.h`: driver for the T-Display-S3 (via `esp_lcd` from ESP-IDF)
- `Textdisplay/webpage.h`: web page
- `Textdisplay/font.h` and `tools/gen_font.py`: font of the settings page, a reduced Raleway (Light and SemiBold as WOFF2, “Textdisplay Sans”). It lives in the firmware so the page also appears in Raleway in the hotspot without internet. Regenerate with `python3 tools/gen_font.py > Textdisplay/font.h` (needs `pip install fonttools brotli`).
- `platformio.ini`: build for both boards (`esp32s2-lcd` and `t-display-s3`)
- `merge_bin.py`: creates the complete firmware `textdisplay.bin` (per board) during the build
- `web/`: project page for GitHub Pages (DE/EN, light/dark) with a simulation of the display, installing in the browser via ESP Web Tools with board selection (`manifest.json`, `manifest-s3.json`) and a serial console (Web Serial)
- `web/demo/` and `tools/gen_demo.py`: demo page (https://h0lzh0lz.github.io/esp32-textdisplay/demo/): the real settings page from `webpage.h`, whose preview the script simulates and extends with BOOT/RESET buttons and a board selection (dropdown built from the firmware board data) (one page, no device needed; building blocks in `web/demo/demo.html`). The display is ported from the firmware (same pixels); character set, defaults, value ranges and board data are read from the sources by the script. CI generates it on every push (`python3 tools/gen_demo.py site/demo/index.html`).
- `docs/Anleitung-A4.pdf`: guide for printing (2 pages, double-sided) (source: `docs/anleitung-a4/anleitung.html`; English: `docs/Anleitung-A4-EN.pdf` from `anleitung-en.html`;
  open in the browser and print as PDF: A4, margins “None”, background graphics on)
- `fonts/Raleway-VF.ttf`: source for `font.h` (SIL Open Font License, see `fonts/OFL.txt`)
- `docs/anleitung-a4/fonts/`: Raleway font for the guide (SIL Open Font License, see `OFL.txt`)
- `.github/workflows/firmware.yml`: automatic build and release
