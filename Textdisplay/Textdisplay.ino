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

#define DEFAULT_TEXT    ""          // leer: Display zeigt WLAN-Name und Adresse an
#define DEFAULT_AP_SSID "Textdisplay"
#define DEFAULT_AP_PASS ""          // leer = offener Hotspot ohne Passwort
#define HOSTNAME        "textdisplay"
#define BUTTON_PIN      0      // BOOT-Taste
#define MAX_TEXT_LEN    200
#define TIMEZONE        "CET-1CEST,M3.5.0,M10.5.0/3"   // Mitteleuropaeische Zeit inkl. Sommerzeit
#define NTP_SERVER1     "pool.ntp.org"
#define NTP_SERVER2     "time.google.com"
#define CLOCK_CHARS     4      // Uhrzeit HH:MM belegt immer 4 Zeichenplaetze
#define STR_(x) #x
#define STR(x) STR_(x)
#define CHARS_MAX_STR STR(CHARS_MAX)

struct Config {
  String text = DEFAULT_TEXT;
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
  String ssid, pass;           // Heimnetz (optional)
  String apSsid = DEFAULT_AP_SSID, apPass = DEFAULT_AP_PASS;
};

static Config cfg;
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
static String rowText[2];      // zweizeilig: Text je Zeile (ohne Seitenwechsel)
static String pageLines[24];   // zweizeilig, zu lang: umbrochene Zeilen, je 2 bilden eine Seite
static int pageLineCount = 0;  // 0 = keine Seiten, sonst Anzahl der Zeilen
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
  prefs.end();
}

static void saveConfig() {
  prefs.begin("textdisplay", false);
  prefs.putString("text", cfg.text);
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
  // Zeilenumbruch: nur einer zaehlt (Beginn der zweiten Zeile), weitere werden zu Leerzeichen
  cfg.text.replace("\r", "");
  int nl = cfg.text.indexOf('\n');
  for (int i = nl + 1; nl >= 0 && i < (int)cfg.text.length(); i++)
    if (cfg.text[i] == '\n') cfg.text.setCharAt(i, ' ');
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
}

// Anzahl der Zeichenplaetze: im Uhrzeit-Modus immer 4 (HH:MM), sonst wie eingestellt
static int slots() { return cfg.clock ? CLOCK_CHARS : cfg.chars; }

// Zusaetzlicher Abstand zwischen Stunden und Minuten fuer den Doppelpunkt (nur Uhrzeit)
static float colonExtra(const SegGeometry &g) { return cfg.clock ? g.w * 0.3f : 0.0f; }

// Abstand zwischen den Zeilen bei zweizeiliger Anzeige
static int rowGapFor(int h) { return max(3, (int)lroundf(h * 0.18f)); }

// Obere Kante von Zeile r (0 oder 1); einzeilig: vertikal mittig
static int rowY(int r) {
  int block = cfg.rows * seg.cellH + (cfg.rows - 1) * rowGapPx;
  return (LCD_H - block) / 2 + r * (seg.cellH + rowGapPx);
}

// Zweizeiliger Text: Zeilenumbruch aus der Eingabe uebernehmen oder an Wortgrenzen
// umbrechen. Passt der Text nicht in zwei Zeilen, wird er in Seiten zu je zwei Zeilen geteilt.
static void layoutRows() {
  rowText[0] = rowText[1] = "";
  pageLineCount = 0;
  if (cfg.rows < 2) return;
  int nl = cfg.text.indexOf('\n');
  if (nl >= 0) {                                   // Umbruch von Hand: jede Zeile fuer sich
    rowText[0] = toDisplayText(cfg.text.substring(0, nl));
    rowText[1] = toDisplayText(cfg.text.substring(nl + 1));
    return;
  }
  String t = toDisplayText(cfg.text);
  int n = cfg.chars, cnt = 0;
  String line;
  int i = 0;
  while (i <= (int)t.length() && cnt < 24) {
    int sp = t.indexOf(' ', i);
    if (sp < 0) sp = t.length();
    String word = t.substring(i, sp);
    i = sp + 1;
    while ((int)word.length() > n && cnt < 24) {   // zu langes Wort hart teilen
      if (line.length()) { pageLines[cnt++] = line; line = ""; }
      if (cnt < 24) pageLines[cnt++] = word.substring(0, n);
      word = word.substring(n);
    }
    if (!word.length()) continue;
    if (!line.length()) line = word;
    else if ((int)(line.length() + 1 + word.length()) <= n) line += " " + word;
    else { pageLines[cnt++] = line; line = word; }
  }
  if (line.length() && cnt < 24) pageLines[cnt++] = line;
  if (cnt <= 2) {
    rowText[0] = cnt > 0 ? pageLines[0] : "";
    rowText[1] = cnt > 1 ? pageLines[1] : "";
  } else {
    pageLineCount = cnt;
  }
}

// Uebernimmt die aktuellen Einstellungen in Renderer und Display.
static void applyConfig(bool geometryChanged) {
  clampConfig();
  if (geometryChanged) {
    // groesste Zeichenhoehe, bei der slots() Zeichen in eine Zeile und alle Zeilen aufs Display passen
    SegGeometry g;
    for (int h = LCD_H - 8; h >= 12; h--) {
      g.h = h;
      g.w = h * cfg.width / 100.0f;
      g.t = max(2.0f, h * cfg.thick / 100.0f);
      g.slant = cfg.slant / 100.0f;
      bool fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
      if (fitsH && segTextWidth(g, slots()) + colonExtra(g) <= LCD_W - 2) break;
    }
    seg.build(g);
    rowGapPx = cfg.rows > 1 ? rowGapFor((int)g.h) : 0;
  }
  seg.setColors(cfg.on, ghostColor(), cfg.bg);
  lcd.setOrientation(cfg.flip);
  lcd.setBacklight((uint8_t)(cfg.bright * 255 / 100));
  String r0 = rowText[0], r1 = rowText[1];
  int pc = pageLineCount;
  layoutRows();
  String t = toDisplayText(cfg.text);
  if (t != shownText || r0 != rowText[0] || r1 != rowText[1] || pc != pageLineCount || geometryChanged) {
    shownText = t; scrollPos = 0;
  }
}

static uint32_t parseColor(String s) {
  s.trim();
  if (s.startsWith("#")) s = s.substring(1);
  return strtoul(s.c_str(), nullptr, 16) & 0xFFFFFF;
}

// ---------------------------------------------------------------- Anzeige

static String networkInfo();

static bool timeValid() { return time(nullptr) > 1700000000; }   // nach Nov. 2023 = gestellt

// Uhrzeit HH:MM mit blinkendem Doppelpunkt. Noch nicht gestellt: "--:--".
// Zweizeilig: darunter das Datum TT.MM. (Punkte = Dezimalpunkte der Segmente).
static void drawClock() {
  const SegGeometry &g = seg.geometry();
  int extra = (int)lroundf(colonExtra(g));
  int y0 = rowY(0);
  int x0 = (LCD_W - seg.textWidth(CLOCK_CHARS) - extra) / 2;
  char d[12] = "----", dt[12] = "----";
  bool colon;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  if (timeValid()) {
    struct tm tm;
    localtime_r(&tv.tv_sec, &tm);
    snprintf(d, sizeof d, "%2d%02d", tm.tm_hour % 100, tm.tm_min % 100);
    snprintf(dt, sizeof dt, "%02d%02d", tm.tm_mday % 100, (tm.tm_mon + 1) % 100);
    colon = tv.tv_usec < 500000;
  } else {
    colon = millis() % 1000 < 500;
  }
  if (cfg.rows > 1) {
    int xd = (LCD_W - seg.textWidth(CLOCK_CHARS)) / 2;
    for (int i = 0; i < CLOCK_CHARS; i++)
      seg.drawChar(fb, LCD_W, LCD_H, xd + i * seg.advance, rowY(1),
                   segPattern(dt[i]) | ((i == 1 || i == 3) ? (uint32_t)S_DP : 0u));
  }
  for (int i = 0; i < CLOCK_CHARS; i++)
    seg.drawChar(fb, LCD_W, LCD_H, x0 + i * seg.advance + (i >= 2 ? extra : 0), y0, segPattern(d[i]));
  // Doppelpunkt mittig zwischen rechter Kante der 2. und linker Kante der 3. Ziffer
  float cx = x0 + seg.advance + (g.w + seg.advance + extra) * 0.5f;
  seg.drawColon(fb, LCD_W, LCD_H, cx, y0, colon);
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

// Zweizeilig, Text laenger als zwei Zeilen: Seiten zu je zwei Zeilen nacheinander zeigen,
// beim Wechsel ueberblendet. Anzeigedauer je Seite: so lange, wie der Lauftext fuer
// zwei Zeilen braucht, mindestens 2 Sekunden.
static void drawPages() {
  int n = slots();
  int pages = (pageLineCount + 1) / 2;
  double dur = max(2.0, 2.0 * n / cfg.speed);
  double pos = fmod(scrollPos, pages * dur);
  int page = min(pages - 1, (int)(pos / dur));
  int prev = (page + pages - 1) % pages;
  float fade = min(cfg.fade / 1000.0f * 2.0f, (float)dur * 0.25f);
  int mix = fade > 0 ? fadeMix((float)(pos - page * dur) / fade) : 16;
  int x0 = (LCD_W - seg.textWidth(n)) / 2;
  auto slot = [&](int pg, int r, int p) -> uint32_t {      // Zeichen p der Zeile r auf Seite pg, zentriert
    int li = pg * 2 + r;
    if (li >= pageLineCount) return 0;
    const String &s = pageLines[li];
    int idx = p - (n - (int)s.length()) / 2;
    return (idx >= 0 && idx < (int)s.length()) ? segPattern(s[idx]) : 0;
  };
  for (int r = 0; r < 2; r++)
    for (int p = 0; p < n; p++)
      seg.drawCharFade(fb, LCD_W, LCD_H, x0 + p * seg.advance, rowY(r),
                       pages > 1 ? slot(prev, r, p) : slot(page, r, p), slot(page, r, p), pages > 1 ? mix : 16);
}

static void renderFrame(float dt) {
  // Ohne gespeicherten Text: WLAN-Name und Adresse als Einrichtungshinweis zeigen
  static String hint;
  static uint32_t hintAt = 0;
  if (shownText.isEmpty() && (hint.isEmpty() || millis() - hintAt > 5000)) {
    String h = toDisplayText(networkInfo());
    if (h != hint) { hint = h; scrollPos = 0; }
    hintAt = millis();
  }
  const String &txt = (overlayUntil && millis() < overlayUntil) ? overlayText
                    : (shownText.isEmpty() ? hint : shownText);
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
  bool special = overlayUntil || shownText.isEmpty();       // Info/Hinweis: immer einzeilig, mittig
  if (cfg.rows > 1 && !special) {
    if (pageLineCount > 0) drawPages();
    else for (int r = 0; r < 2; r++) drawRow(rowText[r], rowY(r));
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
  String s = "WLAN " + cfg.apSsid;
  if (cfg.apPass.length()) s += " PW " + cfg.apPass;
  s += " IP " + WiFi.softAPIP().toString();
  if (WiFi.status() == WL_CONNECTED) s += " HEIMNETZ IP " + WiFi.localIP().toString();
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

static void handleGetConfig() {
  String j = "{";
  j += "\"text\":\"" + jsonEscape(cfg.text) + "\",";
  j += "\"on\":" + String(cfg.on) + ",\"bg\":" + String(cfg.bg) + ",";
  j += "\"ghost\":" + String(cfg.ghost) + ",";
  j += "\"chars\":" + String(cfg.chars) + ",\"charsmax\":" + String(CHARS_MAX) + ",\"rows\":" + String(cfg.rows) + ",";
  j += "\"width\":" + String(cfg.width) + ",";
  j += "\"thick\":" + String(cfg.thick) + ",\"slant\":" + String(cfg.slant) + ",";
  j += "\"bright\":" + String(cfg.bright) + ",\"speed\":" + String(cfg.speed) + ",";
  j += "\"gap\":" + String(cfg.gap) + ",\"fade\":" + String(cfg.fade) + ",\"flip\":" + String(cfg.flip ? "true" : "false") + ",";
  j += "\"clock\":" + String(cfg.clock ? "true" : "false") + ",";
  j += "\"tsrc\":\"" + String(!timeValid() ? "none" : timeSource == TIME_NTP ? "ntp" : "manual") + "\",";
  j += "\"now\":" + String((uint32_t)time(nullptr)) + ",";
  j += "\"board\":\"" BOARD_NAME "\",";
  j += "\"ssid\":\"" + jsonEscape(cfg.ssid) + "\",\"apssid\":\"" + jsonEscape(cfg.apSsid) + "\",";
  j += "\"apopen\":" + String(cfg.apPass.isEmpty() ? "true" : "false") + ",";
  j += "\"apip\":\"" + WiFi.softAPIP().toString() + "\",";
  j += "\"staip\":\"" + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String()) + "\"}";
  server.send(200, "application/json", j);
}

static void handlePostConfig() {
  int oc = cfg.chars, orw = cfg.rows, ow = cfg.width, ot = cfg.thick, os = cfg.slant;
  bool ock = cfg.clock;
  if (server.hasArg("text"))   cfg.text = server.arg("text");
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
  d.text = cfg.text;
  d.ssid = cfg.ssid; d.pass = cfg.pass;
  d.apSsid = cfg.apSsid; d.apPass = cfg.apPass;
  d.clock = cfg.clock;
  cfg = d;
  applyConfig(true);
  saveConfig();
  Serial.println("Darstellung auf Standard zurueckgesetzt (Text und WLAN unveraendert)");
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
  if (ms < 1.7e12) { server.send(400, "text/plain", "Ungueltige Zeit"); return; }
  setTimeEpoch(ms / 1000.0, TIME_MANUAL);
  Serial.println("Uhrzeit vom Browser uebernommen");
  server.send(200, "text/plain", "OK");
}

static void onNtpSync(struct timeval *) {
  timeSource = TIME_NTP;
}

static void handlePostWifi() {
  String apPass = server.arg("appass");
  bool apOpen = server.arg("apopen") == "1";
  if (!apOpen && apPass.length() > 0 && apPass.length() < 8) {
    server.send(400, "text/plain", "Hotspot-Passwort muss mindestens 8 Zeichen haben.");
    return;
  }
  if (!apOpen && apPass.isEmpty() && cfg.apPass.isEmpty()) {
    server.send(400, "text/plain", "Bitte ein Hotspot-Passwort eingeben oder \"ohne Passwort\" anhaken.");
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

  // Zeitzone immer setzen; NTP nur sinnvoll, wenn ein Heimnetz (mit Internet) eingetragen ist.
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
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/wifi", HTTP_POST, handlePostWifi);
  server.on("/api/defaults", HTTP_POST, handlePostDefaults);
  server.on("/api/time", HTTP_POST, handlePostTime);
  server.onNotFound(handleNotFound);
  server.begin();
}

// ---------------------------------------------------------------- Konsole

static void printHelp() {
  Serial.println(F(
    "\nTextdisplay - Text einfach eintippen und Enter druecken.\n"
    "Befehle beginnen mit / :\n"
    "  /text <Text>          Text setzen, der selbst mit / beginnt\n"
    "  /color <RRGGBB>       Leuchtfarbe (z.B. /color 2060FF)\n"
    "  /background <RRGGBB>  Hintergrundfarbe\n"
    "  /ghost <0-30>         Helligkeit unbeleuchteter Segmente in % (0 = aus)\n"
    "  /chars <3-" CHARS_MAX_STR ">         Zeichen je Zeile\n"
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
    "  /wifi <SSID> [Passw]  mit Heimnetz verbinden (ohne SSID: trennen)\n"
    "  /hotspot <SSID> [PW]  eigenen Hotspot einstellen (ohne PW = offen, sonst min. 8 Zeichen)\n"
    "  /info                 Einstellungen und Netzwerk anzeigen\n"
    "  /defaults             Darstellung auf Standard (Text und WLAN bleiben)\n"
    "  /reset                Werkseinstellungen (alles, auch Text und WLAN)\n"
    "  /restart              Controller neu starten\n"
    "  /help                 diese Hilfe"));
}

static void printTime() {
  if (!timeValid()) { Serial.println("Uhrzeit: noch nicht gestellt"); return; }
  time_t now = time(nullptr);
  struct tm tm;
  localtime_r(&now, &tm);
  Serial.printf("Uhrzeit: %02d.%02d.%04d %02d:%02d:%02d (%s)\n", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900,
                tm.tm_hour, tm.tm_min, tm.tm_sec, timeSource == TIME_NTP ? "NTP" : "manuell");
}

static void printInfo() {
  Serial.printf("Board: %s\n", BOARD_NAME);
  Serial.printf("Anzeige: %s, Text: %s\n", cfg.clock ? "Uhrzeit" : "Text", cfg.text.c_str());
  printTime();
  Serial.printf("Farbe %06X, Hintergrund %06X, unbeleuchtet %d%%\n", (unsigned)cfg.on, (unsigned)cfg.bg, cfg.ghost);
  Serial.printf("Zeilen %d, Zeichen je Zeile %d (max. %d), Breite %d%%, Staerke %d%%, Schraeg %d%%, Hell %d%%\n",
                cfg.rows, cfg.chars, CHARS_MAX, cfg.width, cfg.thick, cfg.slant, cfg.bright);
  Serial.printf("Tempo %d Zeichen/s, Abstand %d Leerstellen, Ueberblendung %d ms, gedreht %d\n", cfg.speed, cfg.gap, cfg.fade, cfg.flip);
  Serial.printf("Hotspot: %s (Passwort: %s) -> http://%s/\n", cfg.apSsid.c_str(),
                cfg.apPass.length() ? cfg.apPass.c_str() : "(offen)", WiFi.softAPIP().toString().c_str());
  if (cfg.ssid.length())
    Serial.printf("Heimnetz: %s, %s\n", cfg.ssid.c_str(),
                  WiFi.status() == WL_CONNECTED ? ("http://" + WiFi.localIP().toString() + "/ bzw. http://" HOSTNAME ".local/").c_str()
                                                : "nicht verbunden");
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

static void setText(const String &t) {
  cfg.text = t;
  applyConfig(false);
  saveConfig();
  Serial.printf("Text gespeichert: %s\n", cfg.text.c_str());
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
      Serial.println("Fehler: /time HH:MM oder /time HH:MM:SS");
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
        Serial.println("Fehler: /hotspot <SSID> [Passwort mit min. 8 Zeichen]");
        return;
      }
      cfg.apSsid = ssid; cfg.apPass = pw;
    }
    saveConfig();
    Serial.println("Gespeichert, starte neu ...");
    delay(300);
    ESP.restart();
  }
  else if (cmd == "wifi" && none) {          // "/wifi" allein: Heimnetz trennen
    cfg.ssid = ""; cfg.pass = "";
    saveConfig();
    Serial.println("Heimnetz entfernt, starte neu ...");
    delay(300);
    ESP.restart();
  }
  else if (cmd == "info" && none) { printInfo(); return; }
  else if (cmd == "defaults" && none) { resetLookToDefaults(); return; }
  else if (cmd == "reset" && none) {
    prefs.begin("textdisplay", false); prefs.clear(); prefs.end();
    Serial.println("Werkseinstellungen geladen, starte neu ...");
    delay(300);
    ESP.restart();
  }
  else if (cmd == "restart" && none) ESP.restart();
  else if ((cmd == "help" || cmd == "?") && none) { printHelp(); return; }
  else {
    Serial.printf("Unbekannter Befehl oder falsche Angabe: /%s  (/help zeigt alle Befehle)\n", line.c_str());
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
  Serial.printf("Taste: Anzeige gedreht (%d)\n", cfg.flip);
}

static void onDoubleClick() {
  if (overlayUntil) {                     // Info laeuft schon -> ausblenden
    overlayUntil = 0;
    scrollPos = 0;
  } else {
    showOverlay(networkInfo(), 30000);
  }
  Serial.println("Taste: WLAN-Info");
}

static void onLongPress() {
  cfg.apPass = "";
  saveConfig();
  WiFi.softAP(cfg.apSsid.c_str());        // Hotspot sofort ohne Passwort neu starten
  showOverlay("WLAN-Passwort zurueckgesetzt - Hotspot " + cfg.apSsid + " ohne Passwort", 20000);
  Serial.println("Taste: WLAN-Passwort zurueckgesetzt, Hotspot ist offen");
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
