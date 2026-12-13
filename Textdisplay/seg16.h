// 16-Segment-Schrift: Zeichensatz, Geometrie und Renderer.
//
// Segmentbezeichnungen (plus Dezimalpunkt DP):
//
//     --A1--- ---A2--
//    |\       |       /|
//    F  H     I     J  B
//    |    \   |   /    |
//     --G1--- ---G2--
//    |    /   |   \    |
//    E  M     L     K  C
//    |/       |       \|
//     --D1--- ---D2--   DP
//
// Die Geometrie wird einmal pro Einstellungsaenderung in eine "Segmentkarte"
// gerastert (je Pixel: Segmentnummer + Abdeckung fuer Kantenglaettung).
// Beim Zeichnen muss dann nur noch nachgeschaut werden, ob das Segment des
// jeweiligen Zeichens leuchtet - das ist sehr schnell.
#pragma once
#include <Arduino.h>
#include <math.h>

enum : uint32_t {
  S_A1 = 1u << 0,  S_A2 = 1u << 1,  S_B  = 1u << 2,  S_C  = 1u << 3,
  S_D2 = 1u << 4,  S_D1 = 1u << 5,  S_E  = 1u << 6,  S_F  = 1u << 7,
  S_G1 = 1u << 8,  S_G2 = 1u << 9,  S_H  = 1u << 10, S_I  = 1u << 11,
  S_J  = 1u << 12, S_K  = 1u << 13, S_L  = 1u << 14, S_M  = 1u << 15,
  S_DP = 1u << 16,
};
static const int SEG_COUNT = 17;

// Zeichensatz ASCII 32..126 (Kleinbuchstaben werden auf Grossbuchstaben abgebildet)
static const uint32_t SEG_FONT[95] = {
  0,                                        // ' '
  S_I | S_DP,                                   // '!'
  S_F | S_I,                                    // '"'
  S_B | S_C | S_D1 | S_D2 | S_G1 | S_G2 | S_I | S_L,        // '#'
  S_A1 | S_A2 | S_F | S_G1 | S_G2 | S_C | S_D1 | S_D2 | S_I | S_L, // '$'
  S_A1 | S_F | S_I | S_G1 | S_J | S_M | S_G2 | S_L | S_C | S_D2,   // '%'
  S_A1 | S_H | S_I | S_G1 | S_E | S_D1 | S_D2 | S_K,        // '&'
  S_J,                                        // '\''
  S_J | S_K,                                    // '('
  S_H | S_M,                                    // ')'
  S_G1 | S_G2 | S_H | S_I | S_J | S_K | S_L | S_M,          // '*'
  S_G1 | S_G2 | S_I | S_L,                          // '+'
  S_M,                                        // ','
  S_G1 | S_G2,                                  // '-'
  S_DP,                                       // '.'
  S_J | S_M,                                    // '/'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_E | S_F | S_J | S_M, // '0'
  S_B | S_C | S_J,                                // '1'
  S_A1 | S_A2 | S_B | S_G1 | S_G2 | S_E | S_D1 | S_D2,      // '2'
  S_A1 | S_A2 | S_B | S_G2 | S_C | S_D1 | S_D2,           // '3'
  S_F | S_G1 | S_G2 | S_B | S_C,                      // '4'
  S_A1 | S_A2 | S_F | S_G1 | S_G2 | S_C | S_D1 | S_D2,      // '5'
  S_A1 | S_A2 | S_F | S_E | S_D1 | S_D2 | S_C | S_G1 | S_G2,  // '6'
  S_A1 | S_A2 | S_B | S_C,                          // '7'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_E | S_F | S_G1 | S_G2, // '8'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_F | S_G1 | S_G2,  // '9'
  0,                                        // ':'  (nicht darstellbar)
  0,                                        // ';'  (nicht darstellbar)
  S_J | S_K,                                    // '<'
  S_G1 | S_G2 | S_D1 | S_D2,                        // '='
  S_H | S_M,                                    // '>'
  S_A1 | S_A2 | S_B | S_G2 | S_L | S_DP,                // '?'
  0,                                        // '@'  (nicht darstellbar)
  S_A1 | S_A2 | S_B | S_C | S_E | S_F | S_G1 | S_G2,        // 'A'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_G2 | S_I | S_L,   // 'B'
  S_A1 | S_A2 | S_F | S_E | S_D1 | S_D2,                // 'C'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_I | S_L,        // 'D'
  S_A1 | S_A2 | S_F | S_E | S_D1 | S_D2 | S_G1,           // 'E'
  S_A1 | S_A2 | S_F | S_E | S_G1,                     // 'F'
  S_A1 | S_A2 | S_F | S_E | S_D1 | S_D2 | S_C | S_G2,       // 'G'
  S_F | S_E | S_B | S_C | S_G1 | S_G2,                  // 'H'
  S_A1 | S_A2 | S_I | S_L | S_D1 | S_D2,                // 'I'
  S_B | S_C | S_D1 | S_D2 | S_E,                      // 'J'
  S_F | S_E | S_G1 | S_J | S_K,                       // 'K'
  S_F | S_E | S_D1 | S_D2,                          // 'L'
  S_F | S_E | S_H | S_J | S_B | S_C,                    // 'M'
  S_F | S_E | S_H | S_K | S_B | S_C,                    // 'N'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_E | S_F,        // 'O'
  S_A1 | S_A2 | S_B | S_F | S_E | S_G1 | S_G2,            // 'P'
  S_A1 | S_A2 | S_B | S_C | S_D1 | S_D2 | S_E | S_F | S_K,    // 'Q'
  S_A1 | S_A2 | S_B | S_F | S_E | S_G1 | S_G2 | S_K,        // 'R'
  S_A1 | S_A2 | S_F | S_G1 | S_G2 | S_C | S_D1 | S_D2,      // 'S'
  S_A1 | S_A2 | S_I | S_L,                          // 'T'
  S_F | S_E | S_D1 | S_D2 | S_C | S_B,                  // 'U'
  S_F | S_E | S_M | S_J,                            // 'V'
  S_F | S_E | S_M | S_K | S_C | S_B,                    // 'W'
  S_H | S_J | S_K | S_M,                            // 'X'
  S_H | S_J | S_L,                                // 'Y'
  S_A1 | S_A2 | S_J | S_M | S_D1 | S_D2,                // 'Z'
  S_A2 | S_I | S_L | S_D2,                          // '['
  S_H | S_K,                                    // '\\'
  S_A1 | S_I | S_L | S_D1,                          // ']'
  S_M | S_K,                                    // '^'
  S_D1 | S_D2,                                  // '_'
  S_H,                                        // '`'
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,    // a..m  -> Grossbuchstaben
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,    // n..z
  S_A2 | S_I | S_L | S_D2 | S_G1,                     // '{'
  S_I | S_L,                                    // '|'
  S_A1 | S_I | S_L | S_D1 | S_G2,                     // '}'
  0,                                        // '~'  (nicht darstellbar)
};

static inline uint32_t segPattern(char c) {
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c < 32 || c > 126) c = '?';
  return SEG_FONT[c - 32];
}

// true, wenn das (ASCII-)Zeichen eine Darstellung in der 16-Segment-Schrift hat
static inline bool segDisplayable(char c) {
  if (c == ' ') return true;
  if (c < 32 || c > 126) return false;
  return segPattern(c) != 0;
}

// Wandelt UTF-8-Text in darstellbare ASCII-Zeichen um (Umlaute -> ae/oe/ue, ß -> ss).
// Zeichen ohne Darstellung (Emojis, Akzente, ':' usw.) werden entfernt,
// dabei entstehende doppelte Leerzeichen zusammengefasst.
static String toDisplayText(const String &in) {
  String raw;
  const uint8_t *s = (const uint8_t *)in.c_str();
  while (*s) {
    uint8_t ch = *s;
    if (ch < 0x80) {
      char c = (ch < 32) ? ' ' : (char)ch;     // Tab/Zeilenumbruch -> Leerzeichen
      if (segDisplayable(c)) raw += c;
      s++;
      continue;
    }
    uint32_t cp = 0;
    int len = 0;
    if ((ch & 0xE0) == 0xC0) { cp = ch & 0x1F; len = 1; }
    else if ((ch & 0xF0) == 0xE0) { cp = ch & 0x0F; len = 2; }
    else if ((ch & 0xF8) == 0xF0) { cp = ch & 0x07; len = 3; }
    s++;
    for (int i = 0; i < len && (*s & 0xC0) == 0x80; i++, s++) cp = (cp << 6) | (*s & 0x3F);
    switch (cp) {
      case 0xC4: raw += "Ae"; break;
      case 0xE4: raw += "ae"; break;
      case 0xD6: raw += "Oe"; break;
      case 0xF6: raw += "oe"; break;
      case 0xDC: raw += "Ue"; break;
      case 0xFC: raw += "ue"; break;
      case 0xDF: raw += "ss"; break;
      case 0x20AC: raw += "EUR"; break;
      case 0xA0: raw += ' '; break;            // geschuetztes Leerzeichen
      default: {
        // Buchstaben mit Akzent -> Grundbuchstabe, Gross-/Kleinschreibung bleibt (é -> e, É -> E)
        static const char latin1[] = "AAAAAAACEEEEIIIIDNOOOOO.OUUUUYT.aaaaaaaceeeeiiiidnooooo.ouuuuyty";
        if (cp >= 0xC0 && cp <= 0xFF) {
          char c = latin1[cp - 0xC0];
          if (c != '.') raw += c;
        }
        break;                                 // sonst nicht darstellbar -> weglassen
      }
    }
  }
  String out;
  for (size_t i = 0; i < raw.length(); i++) {
    char c = raw[i];
    if (c == ' ' && (out.length() == 0 || out[out.length() - 1] == ' ')) continue;
    out += c;
  }
  while (out.length() && out[out.length() - 1] == ' ') out.remove(out.length() - 1);
  return out;
}

struct SegGeometry {
  float h = 64;          // Zeichenhoehe in Pixel
  float w = 42;          // Zeichenbreite
  float t = 6;           // Strichstaerke
  float slant = 0.08f;    // Schraegstellung (x-Versatz pro Pixel Hoehe)
};

// Breite in Pixeln, die n Zeichen nebeneinander belegen (inkl. Schraege und DP).
static inline float segTextWidth(const SegGeometry &g, int n) {
  float sp = max(g.t * 1.6f, 4.0f);
  float advance = lroundf(g.w + sp);
  float r = min(g.t * 0.55f, sp * 0.45f);
  float right = max(g.w + g.h * g.slant, g.w + sp * 0.5f + r);
  return (n - 1) * advance + right;
}

class Seg16Renderer {
public:
  int cellW = 0, cellH = 0;   // Groesse der Segmentkarte
  int advance = 0;            // Abstand von Zeichen zu Zeichen
  int visualExtra = 0;        // zusaetzliche Breite durch die Schraege

  ~Seg16Renderer() { free(map_); }

  const SegGeometry &geometry() const { return geo_; }

  // sichtbare Breite von n Zeichen in Pixeln
  int textWidth(int n) const { return n > 0 ? (int)ceilf(segTextWidth(geo_, n)) : 0; }

  bool build(const SegGeometry &g) {
    geo_ = g;
    float t = g.t, ht = t / 2.0f;
    float sp = max(t * 1.6f, 4.0f);   // Zeichenabstand (hier sitzt auch der DP)
    advance = (int)lroundf(g.w + sp);
    visualExtra = (int)ceilf(g.h * g.slant);
    cellW = (int)ceilf(g.w + sp + g.h * g.slant) + 1;
    cellH = (int)ceilf(g.h);

    free(map_);
    map_ = (uint16_t *)malloc(sizeof(uint16_t) * cellW * cellH);
    if (!map_) return false;

    defineSegments(g.w, g.h, t, ht, sp);

    // 4x4 Supersampling je Pixel
    const int SS = 4;
    for (int py = 0; py < cellH; py++) {
      for (int px = 0; px < cellW; px++) {
        uint8_t cnt[SEG_COUNT] = {0};
        for (int sy = 0; sy < SS; sy++) {
          float y = py + (sy + 0.5f) / SS;
          for (int sx = 0; sx < SS; sx++) {
            float x = px + (sx + 0.5f) / SS - (g.h - y) * g.slant;
            for (int s = 0; s < SEG_COUNT; s++) {
              if (inside(s, x, y)) { cnt[s]++; break; }
            }
          }
        }
        int best = -1, bestCnt = 0;
        for (int s = 0; s < SEG_COUNT; s++)
          if (cnt[s] > bestCnt) { bestCnt = cnt[s]; best = s; }
        map_[py * cellW + px] = best < 0 ? 0 : (uint16_t)(((best + 1) << 5) | bestCnt);
      }
    }
    return true;
  }

  // Farbtabellen (Index = Abdeckung 0..16), Werte bereits Byte-getauscht RGB565
  // lutMix_[lv][cov]: Segmentfarbe mit Helligkeitsstufe lv (0 = aus, 16 = an) fuer Ueberblendungen
  void setColors(uint32_t on, uint32_t off, uint32_t bg) {
    for (int lv = 0; lv <= 16; lv++) {
      uint32_t c = mix888(off, on, lv);
      for (int i = 0; i <= 16; i++) lutMix_[lv][i] = blend565(bg, c, i);
    }
    bg_ = blend565(bg, bg, 0);
  }
  uint16_t background() const { return bg_; }

  // Zeichnet ein Zeichen mit linker oberer Ecke (x0,y0) in den Framebuffer.
  void drawChar(uint16_t *fb, int fbW, int fbH, int x0, int y0, uint32_t pattern) const {
    if (!map_) return;
    int xs = max(0, -x0), xe = min(cellW, fbW - x0);
    int ys = max(0, -y0), ye = min(cellH, fbH - y0);
    if (xs >= xe || ys >= ye) return;
    for (int y = ys; y < ye; y++) {
      const uint16_t *m = map_ + y * cellW;
      uint16_t *d = fb + (y0 + y) * fbW + x0;
      for (int x = xs; x < xe; x++) {
        uint16_t v = m[x];
        if (!v) continue;
        int seg = (v >> 5) - 1, cov = v & 31;
        d[x] = lutMix_[(pattern & (1u << seg)) ? 16 : 0][cov];
      }
    }
  }

  // Wie drawChar, aber zwischen zwei Mustern ueberblendet: mix = 0 zeigt from, 16 zeigt to.
  // Segmente, die sich aendern, glimmen auf bzw. ab; gleiche Segmente bleiben unveraendert.
  void drawCharFade(uint16_t *fb, int fbW, int fbH, int x0, int y0,
                    uint32_t from, uint32_t to, int mix) const {
    if (!map_) return;
    mix = constrain(mix, 0, 16);
    int xs = max(0, -x0), xe = min(cellW, fbW - x0);
    int ys = max(0, -y0), ye = min(cellH, fbH - y0);
    if (xs >= xe || ys >= ye) return;
    for (int y = ys; y < ye; y++) {
      const uint16_t *m = map_ + y * cellW;
      uint16_t *d = fb + (y0 + y) * fbW + x0;
      for (int x = xs; x < xe; x++) {
        uint16_t v = m[x];
        if (!v) continue;
        uint32_t bit = 1u << ((v >> 5) - 1);
        int lv = ((from & bit) ? 16 - mix : 0) + ((to & bit) ? mix : 0);
        d[x] = lutMix_[lv][v & 31];
      }
    }
  }

  // Doppelpunkt fuer die Uhrzeit: zwei runde Punkte auf 32 % und 68 % der Hoehe, passend
  // zur Schraege. cx0 = Mitte des Doppelpunkts auf Hoehe der Grundlinie, y0 = Oberkante
  // der Zeichen. lit = leuchtend, sonst in der Farbe der unbeleuchteten Segmente.
  void drawColon(uint16_t *fb, int fbW, int fbH, float cx0, int y0, bool lit) const {
    if (!map_) return;
    float h = geo_.h, r = dotRadius();
    const float ys[2] = {0.32f, 0.68f};
    for (float fy : ys) drawDot(fb, fbW, fbH, cx0 + (h - h * fy) * geo_.slant, y0 + h * fy, r, lit);
  }

  // Einzelner Punkt unten auf der Grundlinie, mittig bei cx0 (Datumspunkt zwischen den Ziffergruppen)
  void drawBaseDot(uint16_t *fb, int fbW, int fbH, float cx0, int y0, bool lit) const {
    if (!map_) return;
    float r = dotRadius();
    drawDot(fb, fbW, fbH, cx0 + r * geo_.slant, y0 + geo_.h - r, r, lit);
  }

  // Schraegstrich fuer das Datum (Englisch: MM/DD/YY) in der Luecke zwischen den Zifferngruppen:
  // cx0 = Mitte der Luecke auf der Grundlinie, gap = Breite der Luecke
  void drawSlash(uint16_t *fb, int fbW, int fbH, float cx0, int y0, float gap) const {
    if (!map_) return;
    float h = geo_.h, rr = max(1.0f, min(dotRadius(), geo_.t * 0.5f));
    float dx = max(0.5f, gap * 0.5f - rr - 0.5f);
    float yb = y0 + h - rr, yt = y0 + rr;
    drawLine(fb, fbW, fbH, cx0 - dx + (y0 + h - yb) * geo_.slant, yb, cx0 + dx + (y0 + h - yt) * geo_.slant, yt, rr);
  }

  float dotRadius() const {
    float t = geo_.t, sp = max(t * 1.6f, 4.0f);
    return min(t * 0.6f, sp * 0.45f);
  }

  // Runder Punkt mit Kantenglaettung (4x4 Abtastungen je Pixel)
  void drawDot(uint16_t *fb, int fbW, int fbH, float cx, float cy, float r, bool lit) const {
    const int SS = 4;
    for (int py = (int)floorf(cy - r - 1); py <= (int)ceilf(cy + r + 1); py++) {
      if (py < 0 || py >= fbH) continue;
      for (int px = (int)floorf(cx - r - 1); px <= (int)ceilf(cx + r + 1); px++) {
        if (px < 0 || px >= fbW) continue;
        int cnt = 0;
        for (int sy = 0; sy < SS; sy++)
          for (int sx = 0; sx < SS; sx++) {
            float dx = px + (sx + 0.5f) / SS - cx, dy = py + (sy + 0.5f) / SS - cy;
            if (dx * dx + dy * dy <= r * r) cnt++;
          }
        if (cnt) fb[py * fbW + px] = lutMix_[lit ? 16 : 0][cnt];
      }
    }
  }

  // Linie mit runden Enden (Abstand zur Strecke <= r), 4x4 Abtastungen je Pixel
  void drawLine(uint16_t *fb, int fbW, int fbH, float x1, float y1, float x2, float y2, float r) const {
    const int SS = 4;
    float vx = x2 - x1, vy = y2 - y1, vv = vx * vx + vy * vy;
    for (int py = (int)floorf(min(y1, y2) - r - 1); py <= (int)ceilf(max(y1, y2) + r + 1); py++) {
      if (py < 0 || py >= fbH) continue;
      for (int px = (int)floorf(min(x1, x2) - r - 1); px <= (int)ceilf(max(x1, x2) + r + 1); px++) {
        if (px < 0 || px >= fbW) continue;
        int cnt = 0;
        for (int sy = 0; sy < SS; sy++)
          for (int sx = 0; sx < SS; sx++) {
            float qx = px + (sx + 0.5f) / SS - x1, qy = py + (sy + 0.5f) / SS - y1;
            float u = vv > 0 ? (qx * vx + qy * vy) / vv : 0;
            u = u < 0 ? 0 : u > 1 ? 1 : u;
            float ex = qx - u * vx, ey = qy - u * vy;
            if (ex * ex + ey * ey <= r * r) cnt++;
          }
        if (cnt) fb[py * fbW + px] = lutMix_[16][cnt];
      }
    }
  }

private:
  struct Plane { float a, b, c; };          // a*x + b*y + c >= 0
  struct Seg { Plane p[8]; uint8_t n; };
  Seg segs_[SEG_COUNT];
  SegGeometry geo_;
  uint16_t *map_ = nullptr;
  uint16_t lutMix_[17][17], bg_ = 0;

  static uint32_t mix888(uint32_t a, uint32_t b, int lv) {
    uint32_t r = 0;
    for (int sh = 0; sh <= 16; sh += 8) {
      int ca = (a >> sh) & 0xFF, cb = (b >> sh) & 0xFF;
      r |= (uint32_t)(ca + (cb - ca) * lv / 16) << sh;
    }
    return r;
  }

  static uint16_t blend565(uint32_t bg, uint32_t fg, int cov) {
    auto ch = [&](int sh) {
      int b = (bg >> sh) & 0xFF, f = (fg >> sh) & 0xFF;
      return b + (f - b) * cov / 16;
    };
    int r = ch(16), g = ch(8), b = ch(0);
    uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    return (uint16_t)((c >> 8) | (c << 8));
  }

  bool inside(int s, float x, float y) const {
    const Seg &sg = segs_[s];
    for (int i = 0; i < sg.n; i++) {
      const Plane &p = sg.p[i];
      if (p.a * x + p.b * y + p.c < 0) return false;
    }
    return sg.n > 0;
  }

  // Konvexes Polygon -> Halbebenen (Orientierung wird automatisch bestimmt)
  static void addPolygon(Seg &sg, const float (*pt)[2], int n) {
    float cx = 0, cy = 0;
    for (int i = 0; i < n; i++) { cx += pt[i][0]; cy += pt[i][1]; }
    cx /= n; cy /= n;
    for (int i = 0; i < n && sg.n < 8; i++) {
      const float *p0 = pt[i], *p1 = pt[(i + 1) % n];
      float a = -(p1[1] - p0[1]), b = p1[0] - p0[0];
      float c = -(a * p0[0] + b * p0[1]);
      if (a * cx + b * cy + c < 0) { a = -a; b = -b; c = -c; }
      sg.p[sg.n++] = {a, b, c};
    }
  }

  static void hexH(Seg &sg, float xa, float xb, float y, float ht) {
    float p[6][2] = {{xa, y}, {xa + ht, y - ht}, {xb - ht, y - ht},
                     {xb, y}, {xb - ht, y + ht}, {xa + ht, y + ht}};
    sg.n = 0; addPolygon(sg, p, 6);
  }
  static void hexV(Seg &sg, float x, float ya, float yb, float ht) {
    float p[6][2] = {{x, ya}, {x + ht, ya + ht}, {x + ht, yb - ht},
                     {x, yb}, {x - ht, yb - ht}, {x - ht, ya + ht}};
    sg.n = 0; addPolygon(sg, p, 6);
  }
  // Diagonale von (x1,y1) nach (x2,y2), beschnitten auf das Rechteck dazwischen
  static void diag(Seg &sg, float x1, float y1, float x2, float y2, float hw) {
    float dx = x2 - x1, dy = y2 - y1, len = sqrtf(dx * dx + dy * dy);
    if (len < 1) { sg.n = 0; return; }
    dx /= len; dy /= len;
    float nx = -dy * hw, ny = dx * hw;
    float ex = dx * hw * 2, ey = dy * hw * 2;
    float q[4][2] = {{x1 - ex + nx, y1 - ey + ny}, {x2 + ex + nx, y2 + ey + ny},
                     {x2 + ex - nx, y2 + ey - ny}, {x1 - ex - nx, y1 - ey - ny}};
    float r[4][2] = {{min(x1, x2), min(y1, y2)}, {max(x1, x2), min(y1, y2)},
                     {max(x1, x2), max(y1, y2)}, {min(x1, x2), max(y1, y2)}};
    sg.n = 0; addPolygon(sg, q, 4); addPolygon(sg, r, 4);
  }

  void defineSegments(float w, float h, float t, float ht, float sp) {
    float g = max(0.6f, t * 0.15f);           // Luftspalt zwischen Segmenten
    float Lx = ht, Rx = w - ht, Cx = w / 2;
    float Ty = ht, By = h - ht, My = h / 2;

    hexH(segs_[0], Lx + g, Cx - g, Ty, ht);   // A1
    hexH(segs_[1], Cx + g, Rx - g, Ty, ht);   // A2
    hexV(segs_[2], Rx, Ty + g, My - g, ht);   // B
    hexV(segs_[3], Rx, My + g, By - g, ht);   // C
    hexH(segs_[4], Cx + g, Rx - g, By, ht);   // D2
    hexH(segs_[5], Lx + g, Cx - g, By, ht);   // D1
    hexV(segs_[6], Lx, My + g, By - g, ht);   // E
    hexV(segs_[7], Lx, Ty + g, My - g, ht);   // F
    hexH(segs_[8], Lx + g, Cx - g, My, ht);   // G1
    hexH(segs_[9], Cx + g, Rx - g, My, ht);   // G2
    hexV(segs_[11], Cx, Ty + g, My - g, ht);  // I
    hexV(segs_[14], Cx, My + g, By - g, ht);  // L

    float hw = ht * 0.8f;
    float xl1 = Lx + ht + g, xl2 = Cx - ht - g;   // linke Haelfte (innen)
    float xr1 = Cx + ht + g, xr2 = Rx - ht - g;   // rechte Haelfte (innen)
    float yt1 = Ty + ht + g, yt2 = My - ht - g;   // obere Haelfte (innen)
    float yb1 = My + ht + g, yb2 = By - ht - g;   // untere Haelfte (innen)
    diag(segs_[10], xl1, yt1, xl2, yt2, hw);  // H
    diag(segs_[12], xr2, yt1, xr1, yt2, hw);  // J
    diag(segs_[13], xr1, yb1, xr2, yb2, hw);  // K
    diag(segs_[15], xl2, yb1, xl1, yb2, hw);  // M

    // Dezimalpunkt
    float dpx = w + sp * 0.5f, r = min(ht * 1.1f, sp * 0.45f);
    float p[8][2];
    for (int i = 0; i < 8; i++) {
      float a = (i + 0.5f) * (float)M_PI / 4;
      p[i][0] = dpx + cosf(a) * r;
      p[i][1] = h - r + sinf(a) * r;
    }
    segs_[16].n = 0; addPolygon(segs_[16], p, 8);
  }
};
