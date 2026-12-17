// Textdisplay
// Text (oder Uhrzeit) im Stil einer 16-Segment-Anzeige, einstellbar per Weboberflaeche
// oder serieller Konsole (USB). Unterstuetzte Boards (Auswahl automatisch ueber den Chip):
//   - Waveshare ESP32-S2-LCD-0.96 (Standard)
//       Arduino IDE: Board "ESP32S2 Dev Module", "USB CDC On Boot: Enabled"
//   - LILYGO T-Display-S3
//       Arduino IDE: Board "LilyGo T-Display-S3" (oder "ESP32S3 Dev Module"), "USB CDC On Boot: Enabled"
// PlatformIO: siehe platformio.ini im Projektordner.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "esp_sntp.h"

#include "display.h"
#include "seg16.h"
#include "webpage.h"
#include "font.h"      // Raleway (verkleinert) fuer die Einstellungsseite, auch ohne Internet

#define DEFAULT_TEXT    ""          // leer: Display zeigt WLAN-Name und Adresse an
#define DEFAULT_AP_SSID "Textdisplay"
#define DEFAULT_AP_PASS ""          // leer = offener Hotspot ohne Passwort
#define HOSTNAME        "textdisplay"
#define BUTTON_PIN      0      // BOOT-Taste
#define MAX_TEXT_LEN    200
#define TIMEZONE        "CET-1CEST,M3.5.0,M10.5.0/3"   // Mitteleuropaeische Zeit inkl. Sommerzeit
#define NTP_SERVER1     "pool.ntp.org"
#define NTP_SERVER2     "time.google.com"
#define STR_(x) #x
#define STR(x) STR_(x)
#define CHARS_MAX_STR STR(CHARS_MAX)

struct Config {
  String text = DEFAULT_TEXT;  // Text (zweizeilig: obere Zeile)
  String text2;                // zweizeilig: Text der unteren Zeile
  uint32_t on = 0xFF3010;      // Leuchtfarbe
  uint32_t bg = 0x000000;      // Hintergrund
  int ghost = 6;               // Helligkeit unbeleuchteter Segmente in % der Leuchtfarbe (0 = aus)
  int chars = 4;               // so viele Zeichen passen genau in eine Zeile (3 bis CHARS_MAX)
  int rows = 1;                // 1 oder 2 Zeilen, beide gleich gross
  int width = 66;              // % der Hoehe
  int thick = 9;               // % der Hoehe
  int slant = 8;               // %
  int bright = 80;             // %
  int speed = 3;               // Lauftext: Schritte (Zeichen) pro Sekunde
  int gap = 3;                 // Lauftext: Leerstellen vor dem Neustart
  int fade = 150;              // Lauftext: Ueberblendung je Schritt in ms (0 = aus)
  bool flip = true;            // Anzeige um 180 Grad gedreht
  bool clock = false;          // Uhrzeit statt Text anzeigen
  String ssid, pass;           // vorhandenes WLAN (optional)
  String apSsid = DEFAULT_AP_SSID, apPass = DEFAULT_AP_PASS;
  String lang;                 // Sprache fuer Display-Meldungen und Konsole: "de", "en" oder leer (noch nicht gewaehlt = Deutsch)
};

static Config cfg;
// Text in der eingestellten Sprache (Display-Meldungen und Konsole)
static inline bool langEn() { return cfg.lang == "en"; }
static inline const char *L(const char *de, const char *en) { return langEn() ? en : de; }
static Preferences prefs;
static Display lcd;
static Seg16Renderer seg;
static WebServer server(80);
static DNSServer dns;
static uint16_t fb[LCD_W * LCD_H];

static String shownText;       // bereits umgewandelter Text (nur ASCII)
static String overlayText;     // temporaerer Text (z.B. WLAN-Info)
static uint32_t overlayUntil = 0;
static int countdownSec = 0;    // >0: Countdown-Ziffer anzeigen (BOOT-Taste lang gedrueckt)
static double scrollPos = 0;   // Laufzeit des aktuellen Inhalts in Sekunden
static String rowText[2];      // zweizeilig: umgewandelter Text je Zeile
static int rowGapPx = 0;       // Abstand zwischen den beiden Zeilen
static uint32_t lastFrame = 0;
// Herkunft der Uhrzeit: keine, per NTP aus dem Internet oder vom Handy/Browser uebernommen
enum TimeSource { TIME_NONE, TIME_NTP, TIME_MANUAL };
static volatile TimeSource timeSource = TIME_NONE;
static bool restartPending = false;
static uint32_t restartAt = 0;

// ---------------------------------------------------------------- Einstellungen

static void loadConfig() {
  prefs.begin("textdisplay", true);
  cfg.text   = prefs.getString("text", cfg.text);
  cfg.text2  = prefs.getString("text2", cfg.text2);
  cfg.on     = prefs.getUInt("on", cfg.on);
  cfg.bg     = prefs.getUInt("bg", cfg.bg);
  cfg.ghost  = prefs.getInt("ghostp", cfg.ghost);
  cfg.chars  = prefs.getInt("chars", cfg.chars);
  cfg.rows   = prefs.getInt("rows", cfg.rows);
  cfg.width  = prefs.getInt("width", cfg.width);
  cfg.thick  = prefs.getInt("thick", cfg.thick);
  cfg.slant  = prefs.getInt("slant", cfg.slant);
  cfg.bright = prefs.getInt("bright", cfg.bright);
  cfg.speed  = prefs.getInt("cps", cfg.speed);
  cfg.gap    = prefs.getInt("gapc", cfg.gap);
  cfg.fade   = prefs.getInt("fade", cfg.fade);
  cfg.flip   = prefs.getBool("flip", cfg.flip);
  cfg.clock  = prefs.getBool("clock", cfg.clock);
  cfg.ssid   = prefs.getString("ssid", cfg.ssid);
  cfg.pass   = prefs.getString("pass", cfg.pass);
  cfg.apSsid = prefs.getString("apssid", cfg.apSsid);
  cfg.apPass = prefs.getString("appass", cfg.apPass);
  cfg.lang   = prefs.getString("lang", cfg.lang);
  prefs.end();
}

static void saveConfig() {
  prefs.begin("textdisplay", false);
  prefs.putString("text", cfg.text);
  prefs.putString("text2", cfg.text2);
  prefs.putUInt("on", cfg.on);
  prefs.putUInt("bg", cfg.bg);
  prefs.putInt("ghostp", cfg.ghost);
  prefs.putInt("chars", cfg.chars);
  prefs.putInt("rows", cfg.rows);
  prefs.putInt("width", cfg.width);
  prefs.putInt("thick", cfg.thick);
  prefs.putInt("slant", cfg.slant);
  prefs.putInt("bright", cfg.bright);
  prefs.putInt("cps", cfg.speed);
  prefs.putInt("gapc", cfg.gap);
  prefs.putInt("fade", cfg.fade);
  prefs.putBool("flip", cfg.flip);
  prefs.putBool("clock", cfg.clock);
  prefs.putString("ssid", cfg.ssid);
  prefs.putString("pass", cfg.pass);
  prefs.putString("apssid", cfg.apSsid);
  prefs.putString("appass", cfg.apPass);
  prefs.putString("lang", cfg.lang);
  prefs.end();
}

// Text in Grossbuchstaben umwandeln (ASCII und Umlaute/Akzente aus Latin-1, ss statt sz).
static String upperText(const String &s) {
  String o;
  o.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (c >= 'a' && c <= 'z') { o += (char)(c - 32); continue; }
    if (c == 0xC3 && i + 1 < s.length()) {
      uint8_t d = s[i + 1];
      if (d == 0x9F) { o += "SS"; i++; continue; }                 // sz -> SS
      if (d >= 0xA0 && d <= 0xBE && d != 0xB7) {                   // a-grave .. thorn (ohne Geteilt-Zeichen)
        o += (char)0xC3; o += (char)(d - 0x20); i++; continue;
      }
    }
    o += (char)c;
  }
  return o;
}

// Farbe der unbeleuchteten Segmente: Leuchtfarbe mit cfg.ghost Prozent Helligkeit
// ueber dem Hintergrund (0 % = wie Hintergrund, also unsichtbar).
static uint32_t ghostColor() {
  uint32_t r = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    int b = (cfg.bg >> sh) & 0xFF, o = (cfg.on >> sh) & 0xFF;
    r |= (uint32_t)(b + (o - b) * cfg.ghost / 100) << sh;
  }
  return r;
}

static void clampConfig() {
  cfg.text = upperText(cfg.text);
  cfg.text2 = upperText(cfg.text2);
  cfg.chars  = constrain(cfg.chars, 3, CHARS_MAX);
  cfg.rows   = constrain(cfg.rows, 1, 2);
  cfg.width  = constrain(cfg.width, 30, 90);
  cfg.thick  = constrain(cfg.thick, 5, 20);
  cfg.slant  = constrain(cfg.slant, 0, 30);
  cfg.bright = constrain(cfg.bright, 5, 100);
  cfg.speed  = constrain(cfg.speed, 1, 10);
  cfg.gap    = constrain(cfg.gap, 0, 10);
  cfg.fade   = constrain(cfg.fade, 0, 500);
  cfg.ghost  = constrain(cfg.ghost, 0, 30);
  cfg.on &= 0xFFFFFF; cfg.bg &= 0xFFFFFF;
  if (cfg.text.length() > MAX_TEXT_LEN) cfg.text = cfg.text.substring(0, MAX_TEXT_LEN);
  if (cfg.text2.length() > MAX_TEXT_LEN) cfg.text2 = cfg.text2.substring(0, MAX_TEXT_LEN);
}

// Uhrzeit-Modus: Ziffern je Zeile haengen von "Zeichen je Zeile" ab.
// Uhrzeit: bis 5 Zeichen HH:MM, ab 6 HH:MM:SS.
// Datum (nur zweizeilig): bis 5 TT.MM., 6-7 TT.MM.JJ, ab 8 TT.MM.JJJJ.
static int clockDigits() { return cfg.chars >= 6 ? 6 : 4; }
static int dateDigits()  { return cfg.rows < 2 ? 0 : cfg.chars >= 8 ? 8 : cfg.chars >= 6 ? 6 : 4; }

// Anzahl der Zeichenplaetze: im Uhrzeit-Modus die breitere Zeile, sonst wie eingestellt
static int slots() { return cfg.clock ? max(clockDigits(), dateDigits()) : cfg.chars; }

// Zusaetzlicher Abstand je Doppelpunkt der Uhrzeit (und je Punkt im Datum)
static float colonGap(const SegGeometry &g) { return g.w * 0.3f; }

// Luecken im Datum wie bei der Uhrzeit: TT.MM. eine (der letzte Punkt ist der Dezimalpunkt),
// TT.MM.JJ und TT.MM.JJJJ zwei. So stehen die Ziffern von Uhrzeit und Datum untereinander.
static int dateGaps() { int n = dateDigits(); return n == 0 ? 0 : n == 4 ? 1 : 2; }

// Englisch: 12-Stunden-Uhr. Ab 8 Zeichen steht "AM"/"PM" ausgeschrieben dahinter (mit einer
// Luecke davor), bei weniger Zeichen passt es nicht und entfaellt.
// Datum dann MM/DD, MM/DD/YY bzw. MM/DD/YYYY.
static int ampmChars() { return langEn() && cfg.chars >= 8 ? 2 : 0; }

// Breite der Uhrzeit-Zeile (mit Platz fuer die Doppelpunkte und ggf. AM/PM)
static float clockWidth(const SegGeometry &g) {
  int n = clockDigits(), a = ampmChars();
  return segTextWidth(g, n + a) + (n / 2 - 1 + (a ? 1 : 0)) * colonGap(g);
}

// Breite der breitesten Zeile bei Geometrie g
static float neededWidth(const SegGeometry &g) {
  if (!cfg.clock) return segTextWidth(g, cfg.chars);
  float t = clockWidth(g);
  return max(t, dateDigits() ? segTextWidth(g, dateDigits()) + dateGaps() * colonGap(g) : 0.0f);
}

// Abstand zwischen den Zeilen bei zweizeiliger Anzeige
static int rowGapFor(int h) { return max(3, (int)lroundf(h * 0.18f)); }

// Obere Kante von Zeile r (0 oder 1); einzeilig: vertikal mittig
static int rowY(int r) {
  int block = cfg.rows * seg.cellH + (cfg.rows - 1) * rowGapPx;
  return (LCD_H - block) / 2 + r * (seg.cellH + rowGapPx);
}

// Zweizeilig: jede Zeile hat ihren eigenen Text
static void layoutRows() {
  rowText[0] = toDisplayText(cfg.text);
  rowText[1] = cfg.rows > 1 ? toDisplayText(cfg.text2) : String();
}

// true, wenn nichts zum Anzeigen da ist (dann erscheint der WLAN-Hinweis)
static bool noText() { return rowText[0].isEmpty() && rowText[1].isEmpty(); }

// Uebernimmt die aktuellen Einstellungen in Renderer und Display.
static void applyConfig(bool geometryChanged) {
  clampConfig();
  if (geometryChanged) {
    // groesste Zeichenhoehe, bei der die breiteste Zeile und alle Zeilen aufs Display passen
    SegGeometry g;
    for (int h = LCD_H - 8; h >= 12; h--) {
      g.h = h;
      g.w = h * cfg.width / 100.0f;
      g.t = max(2.0f, h * cfg.thick / 100.0f);
      g.slant = cfg.slant / 100.0f;
      bool fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
      if (fitsH && neededWidth(g) <= LCD_W - 2) break;
    }
    seg.build(g);
    rowGapPx = cfg.rows > 1 ? rowGapFor((int)g.h) : 0;
  }
  seg.setColors(cfg.on, ghostColor(), cfg.bg);
  lcd.setOrientation(cfg.flip);
  lcd.setBacklight((uint8_t)(cfg.bright * 255 / 100));
  String r0 = rowText[0], r1 = rowText[1];
  layoutRows();
  shownText = rowText[0];
  if (r0 != rowText[0] || r1 != rowText[1] || geometryChanged) scrollPos = 0;
}

static uint32_t parseColor(String s) {
  s.trim();
  if (s.startsWith("#")) s = s.substring(1);
  return strtoul(s.c_str(), nullptr, 16) & 0xFFFFFF;
}

// ---------------------------------------------------------------- Anzeige

static String networkInfo();

static bool timeValid() { return time(nullptr) > 1700000000; }   // nach Nov. 2023 = gestellt

// Linke Kante fuer einen Block der Breite w: mittig, wenn er passt, sonst rechtsbuendig
// (dann bleiben Minuten/Sekunden bzw. Monat/Jahr sichtbar)
static int clockX(int w) { return w <= LCD_W ? (LCD_W - w) / 2 : LCD_W - w; }

// Uhrzeit HH:MM bzw. HH:MM:SS mit blinkenden Doppelpunkten. Noch nicht gestellt: "--:--".
// Englisch: 12 Stunden mit AM/PM und Datum mit Schraegstrichen, Monat zuerst (siehe ampmChars).
// Zweizeilig: darunter das Datum TT.MM., TT.MM.JJ oder TT.MM.JJJJ, mit denselben Luecken wie
// die Uhrzeit (Punkte unten in der Luecke). Gleich viele Ziffern: beide Zeilen stehen genau
// untereinander; sonst jede Zeile mittig.
static void drawClock() {
  const SegGeometry &g = seg.geometry();
  int nT = clockDigits(), nD = dateDigits(), colons = nT / 2 - 1, dg = dateGaps();
  int extra = (int)lroundf(colonGap(g));
  int y0 = rowY(0);
  int na = ampmChars();
  bool en = langEn(), pm = false;
  int x0 = clockX(seg.textWidth(nT + na) + (colons + (na ? 1 : 0)) * extra);
  char d[16] = "--------", dt[16] = "--------";
  bool colon;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  if (timeValid()) {
    struct tm tm;
    localtime_r(&tv.tv_sec, &tm);
    int year = 1900 + tm.tm_year, a = tm.tm_mday % 100, b = (tm.tm_mon + 1) % 100;
    if (en) {                                                  // 12 Stunden, Monat vor Tag
      pm = tm.tm_hour >= 12;
      int h12 = tm.tm_hour % 12 == 0 ? 12 : tm.tm_hour % 12;
      snprintf(d, sizeof d, "%02d%02d%02d", h12, tm.tm_min % 100, tm.tm_sec % 100);
      int t = a; a = b; b = t;
    } else {
      snprintf(d, sizeof d, "%02d%02d%02d", tm.tm_hour % 100, tm.tm_min % 100, tm.tm_sec % 100);
    }
    if (nD == 8) snprintf(dt, sizeof dt, "%02d%02d%04d", a, b, year % 10000);
    else         snprintf(dt, sizeof dt, "%02d%02d%02d", a, b, year % 100);
    colon = tv.tv_usec < 500000;
  } else {
    colon = millis() % 1000 < 500;
  }
  if (nD) {
    int xd = nD == nT ? x0 : clockX(seg.textWidth(nD) + dg * extra);
    int y1 = rowY(1);
    for (int i = 0; i < nD; i++)
      seg.drawChar(fb, LCD_W, LCD_H, xd + i * seg.advance + min(i / 2, dg) * extra, y1,
                   segPattern(dt[i]) | ((nD == 4 && i == 3 && !en) ? (uint32_t)S_DP : 0u));
    for (int k = 0; k < dg; k++) {
      float cx = xd + (2 * k + 1) * seg.advance + k * extra + (g.w + seg.advance + extra) * 0.5f;
      if (en) seg.drawSlash(fb, LCD_W, LCD_H, cx, y1, seg.advance - g.w + extra);
      else    seg.drawBaseDot(fb, LCD_W, LCD_H, cx, y1, true);
    }
  }
  // AM/PM hinter der Uhrzeit, mit Luecke wie nach einem Doppelpunkt (i / 2 * extra)
  const char *ap = !timeValid() ? "  " : pm ? "PM" : "AM";
  for (int i = 0; i < nT + na; i++)
    seg.drawChar(fb, LCD_W, LCD_H, x0 + i * seg.advance + (i / 2) * extra, y0,
                 segPattern(i < nT ? d[i] : ap[i - nT]));
  // Doppelpunkte mittig zwischen den Zweiergruppen
  for (int k = 0; k < colons; k++) {
    float cx = x0 + (2 * k + 1) * seg.advance + k * extra + (g.w + seg.advance + extra) * 0.5f;
    seg.drawColon(fb, LCD_W, LCD_H, cx, y0, colon);
  }
}

// Weicher Verlauf fuer Ueberblendungen: Anteil 0..1 -> Mischstufe 0..16
static int fadeMix(float f) {
  if (f >= 1.0f) return 16;
  if (f <= 0.0f) return 0;
  return (int)(f * f * (3.0f - 2.0f * f) * 16.0f + 0.5f);
}

// Eine Zeile Text an Hoehe y: passt sie, zentriert; sonst Lauftext wie bei echten
// Segmentanzeigen (feste Zeichenplaetze, zeichenweise weiter, nach dem Text cfg.gap
// Leerstellen, jeder Schritt kurz ueberblendet).
static void drawRow(const String &txt, int y0) {
  int n = txt.length();
  int chars = slots();
  if (n <= chars) {
    int x = (LCD_W - seg.textWidth(n)) / 2;
    for (int i = 0; i < n; i++)
      seg.drawChar(fb, LCD_W, LCD_H, x + i * seg.advance, y0, segPattern(txt[i]));
    return;
  }
  int L = n + cfg.gap;                                       // Text + Leerstellen
  double period = 1.0 / cfg.speed;
  double pos = fmod(scrollPos, L * period);
  int start = min(L - 1, (int)(pos / period));
  float fade = min(cfg.fade / 1000.0f, (float)period * 0.5f);  // hoechstens halbe Schrittdauer
  int mix = fade > 0 ? fadeMix((float)(pos - start * period) / fade) : 16;
  auto charAt = [&](int i) -> uint32_t {
    int idx = ((i % L) + L) % L;
    return segPattern(idx < n ? txt[idx] : ' ');
  };
  int x0 = (LCD_W - seg.textWidth(chars)) / 2;
  for (int p = 0; p < chars; p++)
    seg.drawCharFade(fb, LCD_W, LCD_H, x0 + p * seg.advance, y0,
                     charAt(start + p - 1), charAt(start + p), mix);
}

static void renderFrame(float dt) {
  // Ohne gespeicherten Text: WLAN-Name und Adresse als Einrichtungshinweis zeigen
  static String hint;
  static uint32_t hintAt = 0;
  if (noText() && (hint.isEmpty() || millis() - hintAt > 5000)) {
    String h = toDisplayText(networkInfo());
    if (h != hint) { hint = h; scrollPos = 0; }
    hintAt = millis();
  }
  const String &txt = (overlayUntil && millis() < overlayUntil) ? overlayText
                    : (noText() ? hint : shownText);
  if (overlayUntil && millis() >= overlayUntil) { overlayUntil = 0; scrollPos = 0; }

  uint16_t bg = seg.background();
  for (int i = 0; i < LCD_W * LCD_H; i++) fb[i] = bg;

  if (countdownSec > 0) {                   // Reset-Countdown: nur die Ziffer, zentriert
    int x = (LCD_W - seg.textWidth(1)) / 2, y = (LCD_H - seg.cellH) / 2;
    seg.drawChar(fb, LCD_W, LCD_H, x, y, segPattern('0' + countdownSec));
    lcd.push(fb);
    return;
  }

  if (cfg.clock && !(overlayUntil && millis() < overlayUntil)) {
    drawClock();
    lcd.push(fb);
    return;
  }

  scrollPos += dt;
  bool special = overlayUntil || noText();                  // Info/Hinweis statt Text
  int ip = txt.indexOf(" IP ");
  if (cfg.rows > 1 && !special) {
    for (int r = 0; r < 2; r++) drawRow(rowText[r], rowY(r));  // jede Zeile fuer sich, ggf. Lauftext
  } else if (cfg.rows > 1 && ip > 0) {                      // WLAN-Hinweis zweizeilig: oben WLAN, unten IP
    drawRow(txt.substring(0, ip), rowY(0));
    drawRow(txt.substring(ip + 1), rowY(1));
  } else {
    drawRow(txt, (LCD_H - seg.cellH) / 2);
  }
  lcd.push(fb);
}

static void showOverlay(const String &text, uint32_t ms) {
  overlayText = toDisplayText(text);
  overlayUntil = millis() + ms;
  scrollPos = 0;
}

static String networkInfo() {
  String s = String(L("WLAN ", "WIFI ")) + cfg.apSsid;
  if (cfg.apPass.length()) s += " PW " + cfg.apPass;
  s += " IP " + WiFi.softAPIP().toString();
  if (WiFi.status() == WL_CONNECTED) s += " " + cfg.ssid + " IP " + WiFi.localIP().toString();   // verbundenes WLAN: Name und Adresse
  return s;
}

// ---------------------------------------------------------------- Weboberflaeche

static String jsonEscape(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
    else o += c;
  }
  return o;
}

// Anleitung als PDF (DE/EN). Mit PlatformIO in die Firmware eingebettet (board_build.embed_files),
// sonst (Arduino IDE) Weiterleitung auf die PDFs der Projektseite.
#ifdef WITH_MANUAL
extern const uint8_t manualDe[] asm("_binary_docs_Anleitung_A4_pdf_start");
extern const uint8_t manualDeEnd[] asm("_binary_docs_Anleitung_A4_pdf_end");
extern const uint8_t manualEn[] asm("_binary_docs_Anleitung_A4_EN_pdf_start");
extern const uint8_t manualEnEnd[] asm("_binary_docs_Anleitung_A4_EN_pdf_end");
#endif
static void sendManual(bool en) {
#ifdef WITH_MANUAL
  const uint8_t *p = en ? manualEn : manualDe, *e = en ? manualEnEnd : manualDeEnd;
  size_t len = e - p;
  server.sendHeader("Content-Disposition", en ? "inline; filename=\"Textdisplay-Manual.pdf\"" : "inline; filename=\"Textdisplay-Anleitung.pdf\"");
  server.send_P(200, "application/pdf", (const char *)p, len);
#else
  server.sendHeader("Location", en ? "https://h0lzh0lz.github.io/esp32-textdisplay/Anleitung-A4-EN.pdf"
                                   : "https://h0lzh0lz.github.io/esp32-textdisplay/Anleitung-A4.pdf");
  server.send(302, "text/plain", "");
#endif
}

// Bild des Displays fuer die Vorschau der Einstellungsseite: Breite, Hoehe, Merker (je uint16;
// Bit 0: Anzeige gedreht, z. B. per BOOT-Taste),
// dann Laeufe gleicher Pixel als Paare Anzahl (uint16) / Farbe (RGB565 wie im Bildspeicher, High-Byte zuerst)
static void handleScreen() {
  const int N = LCD_W * LCD_H;
  size_t runs = 0;
  for (int i = 0; i < N; runs++) { int k = 1; while (i + k < N && fb[i + k] == fb[i] && k < 65535) k++; i += k; }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(6 + 4 * runs);
  server.send(200, "application/octet-stream", "");
  uint8_t buf[1024];
  uint16_t hd[3] = {LCD_W, LCD_H, (uint16_t)(cfg.flip ? 1 : 0)};
  memcpy(buf, hd, 6);
  size_t n = 6;
  for (int i = 0; i < N;) {
    int k = 1;
    while (i + k < N && fb[i + k] == fb[i] && k < 65535) k++;
    if (n + 4 > sizeof(buf)) { server.sendContent((const char *)buf, n); n = 0; }   // erst senden, dann weiterschreiben
    uint16_t run[2] = {(uint16_t)k, fb[i]};
    memcpy(buf + n, run, 4);
    n += 4;
    i += k;
  }
  if (n) server.sendContent((const char *)buf, n);
}

static void handleGetConfig() {
  String j = "{";
  j += "\"text\":\"" + jsonEscape(cfg.text) + "\",\"text2\":\"" + jsonEscape(cfg.text2) + "\",";
  j += "\"on\":" + String(cfg.on) + ",\"bg\":" + String(cfg.bg) + ",";
  j += "\"ghost\":" + String(cfg.ghost) + ",";
  j += "\"chars\":" + String(cfg.chars) + ",\"charsmax\":" + String(CHARS_MAX) + ",\"rows\":" + String(cfg.rows) + ",";
  j += "\"width\":" + String(cfg.width) + ",";
  j += "\"thick\":" + String(cfg.thick) + ",\"slant\":" + String(cfg.slant) + ",";
  j += "\"bright\":" + String(cfg.bright) + ",\"speed\":" + String(cfg.speed) + ",";
  j += "\"gap\":" + String(cfg.gap) + ",\"fade\":" + String(cfg.fade) + ",\"flip\":" + String(cfg.flip ? "true" : "false") + ",";
  j += "\"flip0\":" + String(Config().flip ? "true" : "false") + ",";   // Standardlage (Vorschau dreht nur bei Abweichung)
  j += "\"clock\":" + String(cfg.clock ? "true" : "false") + ",";
  j += "\"tsrc\":\"" + String(!timeValid() ? "none" : timeSource == TIME_NTP ? "ntp" : "manual") + "\",";
  j += "\"now\":" + String((uint32_t)time(nullptr)) + ",";
  j += "\"board\":\"" BOARD_NAME "\",";
  j += "\"ssid\":\"" + jsonEscape(cfg.ssid) + "\",\"apssid\":\"" + jsonEscape(cfg.apSsid) + "\",";
  j += "\"apopen\":" + String(cfg.apPass.isEmpty() ? "true" : "false") + ",";
  j += "\"apip\":\"" + WiFi.softAPIP().toString() + "\",";
  j += "\"lang\":\"" + cfg.lang + "\",";
  j += "\"staip\":\"" + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String()) + "\"}";
  server.send(200, "application/json", j);
}

static void handlePostConfig() {
  int oc = cfg.chars, orw = cfg.rows, ow = cfg.width, ot = cfg.thick, os = cfg.slant;
  bool ock = cfg.clock;
  if (server.hasArg("text"))   cfg.text = server.arg("text");
  if (server.hasArg("text2"))  cfg.text2 = server.arg("text2");
  if (server.hasArg("on"))     cfg.on = parseColor(server.arg("on"));
  if (server.hasArg("bg"))     cfg.bg = parseColor(server.arg("bg"));
  if (server.hasArg("ghost"))  cfg.ghost = server.arg("ghost").toInt();
  if (server.hasArg("chars"))  cfg.chars = server.arg("chars").toInt();
  if (server.hasArg("rows"))   cfg.rows = server.arg("rows").toInt();
  if (server.hasArg("width"))  cfg.width = server.arg("width").toInt();
  if (server.hasArg("thick"))  cfg.thick = server.arg("thick").toInt();
  if (server.hasArg("slant"))  cfg.slant = server.arg("slant").toInt();
  if (server.hasArg("bright")) cfg.bright = server.arg("bright").toInt();
  if (server.hasArg("speed"))  cfg.speed = server.arg("speed").toInt();
  if (server.hasArg("gap"))    cfg.gap = server.arg("gap").toInt();
  if (server.hasArg("fade"))   cfg.fade = server.arg("fade").toInt();
  if (server.hasArg("flip"))   cfg.flip = server.arg("flip") == "1";
  if (server.hasArg("clock"))  cfg.clock = server.arg("clock") == "1";
  clampConfig();
  bool geo = oc != cfg.chars || orw != cfg.rows || ow != cfg.width || ot != cfg.thick || os != cfg.slant || ock != cfg.clock;
  applyConfig(geo);
  if (!server.hasArg("live")) saveConfig();   // "live" = nur Vorschau beim Schieben
  server.send(200, "text/plain", "OK");
}

// Darstellung auf Standardwerte zuruecksetzen; Text und WLAN bleiben erhalten.
static void resetLookToDefaults() {
  Config d;
  d.text = cfg.text; d.text2 = cfg.text2;
  d.ssid = cfg.ssid; d.pass = cfg.pass;
  d.apSsid = cfg.apSsid; d.apPass = cfg.apPass;
  d.clock = cfg.clock;
  d.lang = cfg.lang;
  cfg = d;
  applyConfig(true);
  saveConfig();
  Serial.println(L("Darstellung auf Standard zurueckgesetzt (Text und WLAN unveraendert)", "Look reset to defaults (text and Wi-Fi unchanged)"));
}

static void handlePostDefaults() {
  resetLookToDefaults();
  server.send(200, "text/plain", "OK");
}

// Uhrzeit setzen (UTC-Sekunden seit 1970, mit Nachkommastellen). Danach zaehlt die
// interne Uhr des ESP32 selbst weiter.
static void setTimeEpoch(double t, TimeSource src) {
  struct timeval tv;
  tv.tv_sec = (time_t)t;
  tv.tv_usec = (suseconds_t)((t - (double)tv.tv_sec) * 1e6);
  settimeofday(&tv, nullptr);
  timeSource = src;
}

// Vom Browser: "t" = Date.now() in Millisekunden
static void handlePostTime() {
  double ms = server.arg("t").toDouble();
  if (ms < 1.7e12) { server.send(400, "text/plain", "time"); return; }   // Fehlercodes: die Seite zeigt den Text in ihrer Sprache
  setTimeEpoch(ms / 1000.0, TIME_MANUAL);
  Serial.println(L("Uhrzeit vom Browser uebernommen", "Time taken from the browser"));
  server.send(200, "text/plain", "OK");
}

static void onNtpSync(struct timeval *) {
  timeSource = TIME_NTP;
}

static void handlePostWifi() {
  String apPass = server.arg("appass");
  bool apOpen = server.arg("apopen") == "1";
  if (!apOpen && apPass.length() > 0 && apPass.length() < 8) {
    server.send(400, "text/plain", "pw_short");          // Code, die Seite zeigt den Text in ihrer Sprache
    return;
  }
  if (!apOpen && apPass.isEmpty() && cfg.apPass.isEmpty()) {
    server.send(400, "text/plain", "pw_missing");
    return;
  }
  cfg.ssid = server.arg("ssid");
  if (server.arg("pass").length()) cfg.pass = server.arg("pass");
  if (cfg.ssid.isEmpty()) cfg.pass = "";
  if (server.arg("apssid").length()) cfg.apSsid = server.arg("apssid");
  if (apOpen) cfg.apPass = "";
  else if (apPass.length()) cfg.apPass = apPass;
  saveConfig();
  server.send(200, "text/plain", "OK");
  restartPending = true;
  restartAt = millis() + 1500;
}

// Sprache fuer Display-Meldungen und Konsole (die Einstellungsseite schickt sie beim Umschalten mit)
static void handlePostLang() {
  String l = server.arg("lang");
  if (l != "de" && l != "en") { server.send(400, "text/plain", "lang"); return; }
  if (cfg.lang != l) {
    cfg.lang = l;
    // nur die Sprache speichern: noch nicht gespeicherte Vorschau-Werte bleiben ungespeichert
    prefs.begin("textdisplay", false); prefs.putString("lang", cfg.lang); prefs.end();
    applyConfig(true);   // Uhr: englisch mit AM/PM, also andere Breite
    Serial.println(L("Sprache: Deutsch", "Language: English"));
  }
  server.send(200, "text/plain", "OK");
}

static void handleNotFound() {
  // Captive Portal: alle unbekannten Anfragen auf die Startseite umleiten
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

static void setupNetwork() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(HOSTNAME);
  if (cfg.apPass.length() >= 8) WiFi.softAP(cfg.apSsid.c_str(), cfg.apPass.c_str());
  else WiFi.softAP(cfg.apSsid.c_str());
  if (cfg.ssid.length()) WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());

  // Zeitzone immer setzen; NTP nur sinnvoll, wenn ein WLAN (mit Internet) eingetragen ist.
  setenv("TZ", TIMEZONE, 1);
  tzset();
  if (cfg.ssid.length()) {
    sntp_set_time_sync_notification_cb(onNtpSync);
    configTzTime(TIMEZONE, NTP_SERVER1, NTP_SERVER2);
  }

  dns.start(53, "*", WiFi.softAPIP());
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", INDEX_HTML); });
  // Schrift liegt in der Firmware, damit die Seite auch im Hotspot ohne Internet gleich aussieht.
  // Aendert sich nur mit einer neuen Firmware, darf also lange im Browser bleiben.
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", (const char *)FONT_WOFF2, sizeof(FONT_WOFF2));
  });
  server.on("/font-600.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", (const char *)FONT_WOFF2_600, sizeof(FONT_WOFF2_600));
  });
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/screen", HTTP_GET, handleScreen);
  server.on("/Anleitung-A4.pdf", HTTP_GET, [] { sendManual(false); });
  server.on("/Anleitung-A4-EN.pdf", HTTP_GET, [] { sendManual(true); });
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/wifi", HTTP_POST, handlePostWifi);
  server.on("/api/defaults", HTTP_POST, handlePostDefaults);
  server.on("/api/time", HTTP_POST, handlePostTime);
  server.on("/api/lang", HTTP_POST, handlePostLang);
  server.onNotFound(handleNotFound);
  server.begin();
}

// ---------------------------------------------------------------- Konsole

static void printHelp() {
  if (langEn()) Serial.println(F(
    "\nTextdisplay - just type the text and press Enter.\n"
    "Commands start with / :\n"
    "  /text <text>          set a text that itself starts with / (two rows: upper row)\n"
    "  /text2 <text>         text of the lower row (with /rows 2)\n"
    "  /color <RRGGBB>       segment color (e.g. /color 2060FF)\n"
    "  /background <RRGGBB>  background color\n"
    "  /ghost <0-30>         brightness of unlit segments in % (0 = off)\n"
    "  /chars <3-" CHARS_MAX_STR ">         characters per row (clock: from 6 with seconds and year)\n"
    "  /rows <1|2>           one or two rows (two rows with the clock: date below)\n"
    "  /width <30-90>        character width in % of the height\n"
    "  /thickness <5-20>     stroke thickness in % of the height\n"
    "  /slant <0-30>         slant in %\n"
    "  /brightness <5-100>   brightness in %\n"
    "  /speed <1-10>         scroll speed (characters/s)\n"
    "  /gap <0-10>           blanks before the scrolling text restarts\n"
    "  /fade <0-500>         cross-fade per scroll step in ms (0 = off)\n"
    "  /flip <0|1>           rotate the display by 180 degrees\n"
    "  /clock <0|1>          show the time instead of the text\n"
    "  /time [HH:MM[:SS]]    show the time or set it by hand\n"
    "  /wifi <SSID> [pass]   connect to a Wi-Fi network (without SSID: disconnect)\n"
    "  /hotspot <SSID> [PW]  set up the own hotspot (without PW = open, else min. 8 characters)\n"
    "  /lang <de|en>         language of console and display messages (Sprache)\n"
    "  /info                 show settings and network\n"
    "  /defaults             look to defaults (text and Wi-Fi stay)\n"
    "  /reset                factory reset (everything, including text and Wi-Fi)\n"
    "  /restart              restart the controller\n"
    "  /help                 this help"));
  else Serial.println(F(
    "\nTextdisplay - Text einfach eintippen und Enter druecken.\n"
    "Befehle beginnen mit / :\n"
    "  /text <Text>          Text setzen, der selbst mit / beginnt (zweizeilig: obere Zeile)\n"
    "  /text2 <Text>         Text der unteren Zeile (bei /rows 2)\n"
    "  /color <RRGGBB>       Leuchtfarbe (z.B. /color 2060FF)\n"
    "  /background <RRGGBB>  Hintergrundfarbe\n"
    "  /ghost <0-30>         Helligkeit unbeleuchteter Segmente in % (0 = aus)\n"
    "  /chars <3-" CHARS_MAX_STR ">         Zeichen je Zeile (Uhrzeit: ab 6 mit Sekunden und Jahr)\n"
    "  /rows <1|2>           ein- oder zweizeilig (zweizeilig mit Uhrzeit: darunter das Datum)\n"
    "  /width <30-90>        Zeichenbreite in % der Hoehe\n"
    "  /thickness <5-20>     Strichstaerke in % der Hoehe\n"
    "  /slant <0-30>         Schraegstellung in %\n"
    "  /brightness <5-100>   Helligkeit in %\n"
    "  /speed <1-10>         Lauftext-Geschwindigkeit (Zeichen/s)\n"
    "  /gap <0-10>           Leerstellen vor Neustart des Lauftexts\n"
    "  /fade <0-500>         Ueberblendung je Lauftext-Schritt in ms (0 = aus)\n"
    "  /flip <0|1>           Anzeige um 180 Grad drehen\n"
    "  /clock <0|1>          Uhrzeit statt Text anzeigen\n"
    "  /time [HH:MM[:SS]]    Uhrzeit anzeigen bzw. von Hand stellen\n"
    "  /wifi <SSID> [Passw]  mit WLAN verbinden (ohne SSID: trennen)\n"
    "  /hotspot <SSID> [PW]  eigenen Hotspot einstellen (ohne PW = offen, sonst min. 8 Zeichen)\n"
    "  /lang <de|en>         Sprache von Konsole und Display-Meldungen (language)\n"
    "  /info                 Einstellungen und Netzwerk anzeigen\n"
    "  /defaults             Darstellung auf Standard (Text und WLAN bleiben)\n"
    "  /reset                Werkseinstellungen (alles, auch Text und WLAN)\n"
    "  /restart              Controller neu starten\n"
    "  /help                 diese Hilfe"));
}

static void printTime() {
  if (!timeValid()) { Serial.println(L("Uhrzeit: noch nicht gestellt", "Time: not set yet")); return; }
  time_t now = time(nullptr);
  struct tm tm;
  localtime_r(&now, &tm);
  Serial.printf(L("Uhrzeit: %02d.%02d.%04d %02d:%02d:%02d (%s)\n", "Time: %02d.%02d.%04d %02d:%02d:%02d (%s)\n"), tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900,
                tm.tm_hour, tm.tm_min, tm.tm_sec, timeSource == TIME_NTP ? "NTP" : L("manuell", "manual"));
}

static void printInfo() {
  Serial.printf("Board: %s\n", BOARD_NAME);
  Serial.printf(L("Anzeige: %s, Text: %s\n", "Shows: %s, text: %s\n"), cfg.clock ? L("Uhrzeit", "time") : "Text", cfg.text.c_str());
  if (cfg.rows > 1) Serial.printf(L("Text Zeile 2: %s\n", "Text row 2: %s\n"), cfg.text2.c_str());
  printTime();
  Serial.printf(L("Farbe %06X, Hintergrund %06X, unbeleuchtet %d%%\n", "Color %06X, background %06X, unlit %d%%\n"), (unsigned)cfg.on, (unsigned)cfg.bg, cfg.ghost);
  Serial.printf(L("Zeilen %d, Zeichen je Zeile %d (max. %d), Breite %d%%, Staerke %d%%, Schraeg %d%%, Hell %d%%\n",
                  "Rows %d, characters per row %d (max. %d), width %d%%, thickness %d%%, slant %d%%, brightness %d%%\n"),
                cfg.rows, cfg.chars, CHARS_MAX, cfg.width, cfg.thick, cfg.slant, cfg.bright);
  Serial.printf(L("Tempo %d Zeichen/s, Abstand %d Leerstellen, Ueberblendung %d ms, gedreht %d\n",
                  "Speed %d characters/s, gap %d blanks, cross-fade %d ms, rotated %d\n"), cfg.speed, cfg.gap, cfg.fade, cfg.flip);
  Serial.printf(L("Hotspot: %s (Passwort: %s) -> http://%s/\n", "Hotspot: %s (password: %s) -> http://%s/\n"), cfg.apSsid.c_str(),
                cfg.apPass.length() ? cfg.apPass.c_str() : L("(offen)", "(open)"), WiFi.softAPIP().toString().c_str());
  if (cfg.ssid.length())
    Serial.printf(L("WLAN: %s, %s\n", "Wi-Fi: %s, %s\n"), cfg.ssid.c_str(),
                  WiFi.status() == WL_CONNECTED ? ("http://" + WiFi.localIP().toString() + L("/ bzw. http://", "/ or http://") + HOSTNAME ".local/").c_str()
                                                : L("nicht verbunden", "not connected"));
  Serial.printf(L("Sprache: %s (/lang de|en)\n", "Language: %s (/lang de|en)\n"), langEn() ? "English" : "Deutsch");
}

static bool isNumber(const String &s) {
  if (s.isEmpty()) return false;
  for (size_t i = 0; i < s.length(); i++) if (!isdigit((uint8_t)s[i])) return false;
  return true;
}

static bool isColor(String s) {
  if (s.startsWith("#")) s = s.substring(1);
  if (s.length() != 6) return false;
  for (size_t i = 0; i < s.length(); i++) if (!isxdigit((uint8_t)s[i])) return false;
  return true;
}

static void setText(const String &t, int row = 1) {
  (row == 2 ? cfg.text2 : cfg.text) = t;
  applyConfig(false);
  saveConfig();
  if (row == 2) Serial.printf(L("Text Zeile 2 gespeichert: %s\n", "Text row 2 saved: %s\n"), cfg.text2.c_str());
  else Serial.printf(L("Text gespeichert: %s\n", "Text saved: %s\n"), cfg.text.c_str());
  if (row == 2 && cfg.rows < 2) Serial.println(L("Hinweis: Zeile 2 erscheint erst mit /rows 2", "Note: row 2 only appears with /rows 2"));
}

// Zeilen, die mit "/" beginnen, sind Befehle (z.B. "/brightness 50").
// Alles andere wird direkt als neuer Text uebernommen und gespeichert.
static void handleCommand(String line) {
  line.trim();
  if (line.isEmpty()) return;
  if (!line.startsWith("/")) { setText(line); return; }
  line = line.substring(1);
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp);
  String arg = sp < 0 ? "" : line.substring(sp + 1);
  cmd.toLowerCase();
  arg.trim();
  bool num = isNumber(arg), col = isColor(arg), none = arg.isEmpty();
  bool flag = arg == "0" || arg == "1";
  bool geo = false;

  if (cmd == "text") { setText(arg); return; }
  if (cmd == "text2") { setText(arg, 2); return; }
  else if (cmd == "color" && col) cfg.on = parseColor(arg);
  else if (cmd == "background" && col) cfg.bg = parseColor(arg);
  else if (cmd == "ghost" && num) cfg.ghost = arg.toInt();
  else if (cmd == "chars" && num) { cfg.chars = arg.toInt(); geo = true; }
  else if (cmd == "rows" && num) { cfg.rows = arg.toInt(); geo = true; }
  else if (cmd == "width" && num) { cfg.width = arg.toInt(); geo = true; }
  else if (cmd == "thickness" && num) { cfg.thick = arg.toInt(); geo = true; }
  else if (cmd == "slant" && num) { cfg.slant = arg.toInt(); geo = true; }
  else if (cmd == "brightness" && num) cfg.bright = arg.toInt();
  else if (cmd == "speed" && num) cfg.speed = arg.toInt();
  else if (cmd == "gap" && num) cfg.gap = arg.toInt();
  else if (cmd == "fade" && num) cfg.fade = arg.toInt();
  else if (cmd == "flip" && flag) cfg.flip = arg == "1";
  else if (cmd == "clock" && flag) { cfg.clock = arg == "1"; geo = true; }
  else if (cmd == "time" && none) { printTime(); return; }
  else if (cmd == "time") {
    int hh, mm, ss = 0;
    if (sscanf(arg.c_str(), "%d:%d:%d", &hh, &mm, &ss) < 2 || hh > 23 || mm > 59 || ss > 59 || hh < 0 || mm < 0 || ss < 0) {
      Serial.println(L("Fehler: /time HH:MM oder /time HH:MM:SS", "Error: /time HH:MM or /time HH:MM:SS"));
      return;
    }
    // Datum beibehalten, falls bekannt; sonst ein beliebiges Datum (Winterzeit)
    time_t now = time(nullptr);
    struct tm tm;
    if (timeValid()) localtime_r(&now, &tm);
    else { memset(&tm, 0, sizeof tm); tm.tm_year = 2026 - 1900; tm.tm_mday = 1; }
    tm.tm_hour = hh; tm.tm_min = mm; tm.tm_sec = ss; tm.tm_isdst = -1;
    setTimeEpoch((double)mktime(&tm), TIME_MANUAL);
    printTime();
    return;
  }
  else if ((cmd == "wifi" || cmd == "hotspot") && !none) {
    int s2 = arg.indexOf(' ');
    String ssid = s2 < 0 ? arg : arg.substring(0, s2);
    String pw = s2 < 0 ? "" : arg.substring(s2 + 1);
    if (cmd == "wifi") { cfg.ssid = ssid; cfg.pass = pw; }
    else {
      if (pw.length() && pw.length() < 8) {
        Serial.println(L("Fehler: /hotspot <SSID> [Passwort mit min. 8 Zeichen]", "Error: /hotspot <SSID> [password with min. 8 characters]"));
        return;
      }
      cfg.apSsid = ssid; cfg.apPass = pw;
    }
    saveConfig();
    Serial.println(L("Gespeichert, starte neu ...", "Saved, restarting ..."));
    delay(300);
    ESP.restart();
  }
  else if (cmd == "wifi" && none) {          // "/wifi" allein: WLAN trennen
    cfg.ssid = ""; cfg.pass = "";
    saveConfig();
    Serial.println(L("WLAN entfernt, starte neu ...", "Wi-Fi removed, restarting ..."));
    delay(300);
    ESP.restart();
  }
  else if (cmd == "lang" && (arg == "de" || arg == "en")) {
    cfg.lang = arg;
    saveConfig();
    applyConfig(true);
    Serial.println(L("Sprache: Deutsch", "Language: English"));
    return;
  }
  else if (cmd == "info" && none) { printInfo(); return; }
  else if (cmd == "defaults" && none) { resetLookToDefaults(); return; }
  else if (cmd == "reset" && none) {
    prefs.begin("textdisplay", false); prefs.clear(); prefs.end();
    Serial.println(L("Werkseinstellungen geladen, starte neu ...", "Factory settings loaded, restarting ..."));
    delay(300);
    ESP.restart();
  }
  else if (cmd == "restart" && none) ESP.restart();
  else if ((cmd == "help" || cmd == "?") && none) { printHelp(); return; }
  else {
    Serial.printf(L("Unbekannter Befehl oder falsche Angabe: /%s  (/help zeigt alle Befehle)\n", "Unknown command or invalid value: /%s  (/help lists all commands)\n"), line.c_str());
    return;
  }

  applyConfig(geo);
  saveConfig();
  Serial.println("OK");
}

static void pollSerial() {
  static String buf;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (buf.length()) handleCommand(buf);
      buf = "";
    } else if (buf.length() < MAX_TEXT_LEN + 20) {
      buf += c;
    }
  }
}

// ---------------------------------------------------------------- BOOT-Taste
// Einfacher Klick: Anzeige um 180 Grad drehen (wird gespeichert).
// Doppelklick:     WLAN-Informationen als Lauftext ein-/ausblenden.
// Lang halten (5 s): WLAN-Passwort des Hotspots zuruecksetzen (Hotspot wieder offen).
//                  In den letzten 3 s zeigt das Display "3", "2", "1".

#define DEBOUNCE_MS     30
#define DOUBLECLICK_MS  400
#define CLICK_MAX_MS    1000     // laenger gedrueckt = kein Klick
#define LONGPRESS_MS    5000     // so lange halten fuer Passwort-Reset
#define COUNTDOWN_MS    3000     // Countdown in den letzten 3 Sekunden

static void onSingleClick() {
  cfg.flip = !cfg.flip;
  applyConfig(false);
  saveConfig();
  Serial.printf(L("Taste: Anzeige gedreht (%d)\n", "Button: display rotated (%d)\n"), cfg.flip);
}

static void onDoubleClick() {
  if (overlayUntil) {                     // Info laeuft schon -> ausblenden
    overlayUntil = 0;
    scrollPos = 0;
  } else {
    showOverlay(networkInfo(), 30000);
  }
  Serial.println(L("Taste: WLAN-Info", "Button: Wi-Fi info"));
}

static void onLongPress() {
  cfg.apPass = "";
  saveConfig();
  WiFi.softAP(cfg.apSsid.c_str());        // Hotspot sofort ohne Passwort neu starten
  showOverlay(String(L("WLAN-Passwort zurueckgesetzt - Hotspot ", "Wi-Fi password reset - hotspot ")) + cfg.apSsid + L(" ohne Passwort", " without password"), 20000);
  Serial.println(L("Taste: WLAN-Passwort zurueckgesetzt, Hotspot ist offen", "Button: Wi-Fi password reset, hotspot is open"));
}

static void pollButton() {
  static bool stable = false, lastRaw = false, longFired = false;
  static uint32_t lastChange = 0, firstRelease = 0, pressStart = 0;
  static uint8_t clicks = 0;
  uint32_t now = millis();

  bool raw = digitalRead(BUTTON_PIN) == LOW;
  if (raw != lastRaw) { lastRaw = raw; lastChange = now; }
  if (now - lastChange >= DEBOUNCE_MS && raw != stable) {
    stable = raw;
    if (stable) {                         // Taste gedrueckt
      pressStart = now;
      longFired = false;
    } else {                              // Taste losgelassen
      countdownSec = 0;                   // Countdown (falls aktiv) abbrechen
      if (!longFired && now - pressStart <= CLICK_MAX_MS) {
        clicks++;
        firstRelease = now;
        if (clicks >= 2) { clicks = 0; onDoubleClick(); }
      } else {
        clicks = 0;
      }
    }
  }

  if (stable && !longFired) {
    uint32_t held = now - pressStart;
    if (held >= LONGPRESS_MS) {
      longFired = true;
      countdownSec = 0;
      clicks = 0;
      onLongPress();
    } else if (held >= LONGPRESS_MS - COUNTDOWN_MS) {
      countdownSec = (LONGPRESS_MS - held + 999) / 1000;   // 3, 2, 1
    }
  }

  if (clicks == 1 && !stable && now - firstRelease > DOUBLECLICK_MS) {
    clicks = 0;
    onSingleClick();
  }
}

// ---------------------------------------------------------------- Hauptprogramm

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  loadConfig();
  lcd.begin();
  applyConfig(true);
  renderFrame(0);
  setupNetwork();
  delay(200);
  printHelp();
  printInfo();
  lastFrame = millis();
}

void loop() {
  dns.processNextRequest();
  server.handleClient();
  pollSerial();

  pollButton();

  if (restartPending && millis() > restartAt) ESP.restart();

  uint32_t now = millis();
  if (now - lastFrame >= 20) {             // ca. 50 Bilder pro Sekunde
    renderFrame((now - lastFrame) / 1000.0f);
    lastFrame = now;
  }
  delay(1);
}
