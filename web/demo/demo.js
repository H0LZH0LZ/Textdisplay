// Textdisplay – Demo: das Gerät im Browser.
// Portierung der Anzeige aus Textdisplay.ino und seg16.h (gleiche Rechenwege, gleiche Pixel,
// Farben in RGB565 wie am LCD) und eine Ersatzschicht für die Schnittstellen /api/… der Firmware.
// Die Seite selbst ist die Einstellungsseite aus webpage.h (mit eingesetzter Vorschau); ihr fetch() landet hier.
// Zeichensatz, Standardwerte, Wertebereiche und Board-Daten setzt tools/gen_demo.py aus den
// Firmware-Quellen ein (TD_DATA).
'use strict';
(function () {
  const D = TD_DATA;
  const AP_IP = '192.168.4.1', STA_IP = '192.168.178.57';   // simulierte Adressen
  const SAVE_KEY = 'textdisplay.demo.';

  // ------------------------------------------------------------ Schrift (seg16.h)
  const S_DP = 1 << 16, SEG_COUNT = 17;
  function segPattern(c) {
    let k = c.charCodeAt(0);
    if (k >= 97 && k <= 122) k -= 32;
    if (k < 32 || k > 126) k = 63;
    return D.font[k - 32];
  }
  function segDisplayable(c) {
    if (c === ' ') return true;
    const k = c.charCodeAt(0);
    if (k < 32 || k > 126) return false;
    return segPattern(c) !== 0;
  }
  const LATIN1 = 'AAAAAAACEEEEIIIIDNOOOOO.OUUUUYT.aaaaaaaceeeeiiiidnooooo.ouuuuyty';
  const SPECIAL = { 0xC4: 'Ae', 0xE4: 'ae', 0xD6: 'Oe', 0xF6: 'oe', 0xDC: 'Ue', 0xFC: 'ue', 0xDF: 'ss', 0x20AC: 'EUR', 0xA0: ' ' };
  // wie toDisplayText(): Umlaute ausschreiben, Nicht-Darstellbares weglassen, Leerzeichen zusammenfassen
  function toDisplayText(s) {
    let raw = '';
    for (const ch of s) {
      const cp = ch.codePointAt(0);
      if (cp < 0x80) { const c = cp < 32 ? ' ' : ch; if (segDisplayable(c)) raw += c; continue; }
      if (SPECIAL[cp] !== undefined) { raw += SPECIAL[cp]; continue; }
      if (cp >= 0xC0 && cp <= 0xFF) { const c = LATIN1[cp - 0xC0]; if (c !== '.') raw += c; }
    }
    let out = '';
    for (const c of raw) { if (c === ' ' && (out === '' || out.endsWith(' '))) continue; out += c; }
    return out.replace(/ +$/, '');
  }
  // wie upperText(): a–z und à–þ groß, ß -> SS
  function upperText(s) {
    let o = '';
    for (const ch of s) {
      const cp = ch.codePointAt(0);
      if (cp >= 97 && cp <= 122) { o += String.fromCharCode(cp - 32); continue; }
      if (cp === 0xDF) { o += 'SS'; continue; }
      if (cp >= 0xE0 && cp <= 0xFE && cp !== 0xF7) { o += String.fromCharCode(cp - 0x20); continue; }
      o += ch;
    }
    return o;
  }
  // Länge wie in der Firmware in Bytes (UTF-8) begrenzen
  function limitBytes(s, n) {
    const b = new TextEncoder().encode(s);
    if (b.length <= n) return s;
    return new TextDecoder().decode(b.slice(0, n)).replace(/�+$/, '');
  }

  const f32 = Math.fround;
  function segTextWidth(g, n) {
    const sp = Math.max(g.t * 1.6, 4), adv = Math.round(g.w + sp), r = Math.min(g.t * 0.55, sp * 0.45);
    const right = Math.max(g.w + g.h * g.slant, g.w + sp * 0.5 + r);
    return (n - 1) * adv + right;
  }

  // ------------------------------------------------------------ Renderer (Seg16Renderer)
  class Seg16 {
    constructor() { this.map = null; this.cellW = 0; this.cellH = 0; this.advance = 0; this.geo = null; this.lut = []; this.bg = 0; this.segs = []; }
    textWidth(n) { return n > 0 ? Math.ceil(segTextWidth(this.geo, n)) : 0; }
    build(g) {
      this.geo = g;
      const t = g.t, ht = t / 2, sp = Math.max(t * 1.6, 4);
      this.advance = Math.round(g.w + sp);
      this.cellW = Math.ceil(g.w + sp + g.h * g.slant) + 1;
      this.cellH = Math.ceil(g.h);
      this.defineSegments(g.w, g.h, t, ht, sp);
      const W = this.cellW, H = this.cellH, SS = 4, map = new Uint16Array(W * H), cnt = new Uint8Array(SEG_COUNT);
      for (let py = 0; py < H; py++) {
        for (let px = 0; px < W; px++) {
          cnt.fill(0);
          for (let sy = 0; sy < SS; sy++) {
            const y = py + (sy + 0.5) / SS;
            for (let sx = 0; sx < SS; sx++) {
              const x = px + (sx + 0.5) / SS - (g.h - y) * g.slant;
              for (let s = 0; s < SEG_COUNT; s++) if (this.inside(s, x, y)) { cnt[s]++; break; }
            }
          }
          let best = -1, bestCnt = 0;
          for (let s = 0; s < SEG_COUNT; s++) if (cnt[s] > bestCnt) { bestCnt = cnt[s]; best = s; }
          map[py * W + px] = best < 0 ? 0 : (((best + 1) << 5) | bestCnt);
        }
      }
      this.map = map;
    }
    setColors(on, off, bg) {
      this.lut = [];
      for (let lv = 0; lv <= 16; lv++) {
        const c = mix888(off, on, lv), row = new Uint16Array(17);
        for (let i = 0; i <= 16; i++) row[i] = blend565(bg, c, i);
        this.lut.push(row);
      }
      this.bg = blend565(bg, bg, 0);
    }
    drawChar(fb, fbW, fbH, x0, y0, pattern) { this.drawCharFade(fb, fbW, fbH, x0, y0, pattern, pattern, 16); }
    drawCharFade(fb, fbW, fbH, x0, y0, from, to, mix) {
      if (!this.map) return;
      mix = Math.max(0, Math.min(16, mix));
      const W = this.cellW, xs = Math.max(0, -x0), xe = Math.min(W, fbW - x0), ys = Math.max(0, -y0), ye = Math.min(this.cellH, fbH - y0);
      if (xs >= xe || ys >= ye) return;
      for (let y = ys; y < ye; y++) {
        const mo = y * W, d = (y0 + y) * fbW + x0;
        for (let x = xs; x < xe; x++) {
          const v = this.map[mo + x];
          if (!v) continue;
          const bit = 1 << ((v >> 5) - 1);
          const lv = ((from & bit) ? 16 - mix : 0) + ((to & bit) ? mix : 0);
          fb[d + x] = this.lut[lv][v & 31];
        }
      }
    }
    dotR() { const t = this.geo.t, sp = Math.max(t * 1.6, 4); return Math.min(t * 0.6, sp * 0.45); }
    drawColon(fb, fbW, fbH, cx0, y0, lit) {
      if (!this.map) return;
      const h = this.geo.h, r = this.dotR();
      for (const fy of [0.32, 0.68]) this.drawDot(fb, fbW, fbH, cx0 + (h - h * fy) * this.geo.slant, y0 + h * fy, r, lit);
    }
    // einzelner Punkt unten auf der Grundlinie (Datumspunkt in der Lücke), wie drawBaseDot()
    drawBaseDot(fb, fbW, fbH, cx0, y0, lit) {
      if (!this.map) return;
      const r = this.dotR();
      this.drawDot(fb, fbW, fbH, cx0 + r * this.geo.slant, y0 + this.geo.h - r, r, lit);
    }
    // Schrägstrich in der Datumslücke (Englisch: MM/DD/YY), wie drawSlash()
    drawSlash(fb, fbW, fbH, cx0, y0, gap) {
      if (!this.map) return;
      const h = this.geo.h, rr = Math.max(1, Math.min(this.dotR(), this.geo.t * 0.5));
      const dx = Math.max(0.5, gap * 0.5 - rr - 0.5), yb = y0 + h - rr, yt = y0 + rr;
      this.drawLine(fb, fbW, fbH, cx0 - dx + (y0 + h - yb) * this.geo.slant, yb, cx0 + dx + (y0 + h - yt) * this.geo.slant, yt, rr);
    }
    drawLine(fb, fbW, fbH, x1, y1, x2, y2, r) {
      const SS = 4, vx = x2 - x1, vy = y2 - y1, vv = vx * vx + vy * vy;
      for (let py = Math.floor(Math.min(y1, y2) - r - 1); py <= Math.ceil(Math.max(y1, y2) + r + 1); py++) {
        if (py < 0 || py >= fbH) continue;
        for (let px = Math.floor(Math.min(x1, x2) - r - 1); px <= Math.ceil(Math.max(x1, x2) + r + 1); px++) {
          if (px < 0 || px >= fbW) continue;
          let n = 0;
          for (let sy = 0; sy < SS; sy++) for (let sx = 0; sx < SS; sx++) {
            const qx = px + (sx + 0.5) / SS - x1, qy = py + (sy + 0.5) / SS - y1;
            const u = Math.min(1, Math.max(0, vv > 0 ? (qx * vx + qy * vy) / vv : 0));
            const ex = qx - u * vx, ey = qy - u * vy;
            if (ex * ex + ey * ey <= r * r) n++;
          }
          if (n) fb[py * fbW + px] = this.lut[16][n];
        }
      }
    }
    drawDot(fb, fbW, fbH, cx, cy, r, lit) {
      const SS = 4;
      for (let py = Math.floor(cy - r - 1); py <= Math.ceil(cy + r + 1); py++) {
        if (py < 0 || py >= fbH) continue;
        for (let px = Math.floor(cx - r - 1); px <= Math.ceil(cx + r + 1); px++) {
          if (px < 0 || px >= fbW) continue;
          let n = 0;
          for (let sy = 0; sy < SS; sy++) for (let sx = 0; sx < SS; sx++) {
            const dx = px + (sx + 0.5) / SS - cx, dy = py + (sy + 0.5) / SS - cy;
            if (dx * dx + dy * dy <= r * r) n++;
          }
          if (n) fb[py * fbW + px] = this.lut[lit ? 16 : 0][n];
        }
      }
    }
    inside(s, x, y) {
      const p = this.segs[s];
      if (!p || !p.length) return false;
      for (let i = 0; i < p.length; i++) if (p[i][0] * x + p[i][1] * y + p[i][2] < 0) return false;
      return true;
    }
    defineSegments(w, h, t, ht, sp) {
      const S = this.segs = [];
      for (let i = 0; i < SEG_COUNT; i++) S.push([]);
      const addPolygon = (sg, pt) => {
        let cx = 0, cy = 0;
        for (const q of pt) { cx += q[0]; cy += q[1]; }
        cx /= pt.length; cy /= pt.length;
        for (let i = 0; i < pt.length && sg.length < 8; i++) {
          const p0 = pt[i], p1 = pt[(i + 1) % pt.length];
          let a = -(p1[1] - p0[1]), b = p1[0] - p0[0], c = -(a * p0[0] + b * p0[1]);
          if (a * cx + b * cy + c < 0) { a = -a; b = -b; c = -c; }
          sg.push([a, b, c]);
        }
      };
      const hexH = (s, xa, xb, y) => addPolygon(S[s], [[xa, y], [xa + ht, y - ht], [xb - ht, y - ht], [xb, y], [xb - ht, y + ht], [xa + ht, y + ht]]);
      const hexV = (s, x, ya, yb) => addPolygon(S[s], [[x, ya], [x + ht, ya + ht], [x + ht, yb - ht], [x, yb], [x - ht, yb - ht], [x - ht, ya + ht]]);
      const diag = (s, x1, y1, x2, y2, hw) => {
        let dx = x2 - x1, dy = y2 - y1;
        const len = Math.sqrt(dx * dx + dy * dy);
        if (len < 1) return;
        dx /= len; dy /= len;
        const nx = -dy * hw, ny = dx * hw, ex = dx * hw * 2, ey = dy * hw * 2;
        addPolygon(S[s], [[x1 - ex + nx, y1 - ey + ny], [x2 + ex + nx, y2 + ey + ny], [x2 + ex - nx, y2 + ey - ny], [x1 - ex - nx, y1 - ey - ny]]);
        addPolygon(S[s], [[Math.min(x1, x2), Math.min(y1, y2)], [Math.max(x1, x2), Math.min(y1, y2)], [Math.max(x1, x2), Math.max(y1, y2)], [Math.min(x1, x2), Math.max(y1, y2)]]);
      };
      const g = Math.max(0.6, t * 0.15), Lx = ht, Rx = w - ht, Cx = w / 2, Ty = ht, By = h - ht, My = h / 2;
      hexH(0, Lx + g, Cx - g, Ty); hexH(1, Cx + g, Rx - g, Ty);          // A1 A2
      hexV(2, Rx, Ty + g, My - g); hexV(3, Rx, My + g, By - g);          // B C
      hexH(4, Cx + g, Rx - g, By); hexH(5, Lx + g, Cx - g, By);          // D2 D1
      hexV(6, Lx, My + g, By - g); hexV(7, Lx, Ty + g, My - g);          // E F
      hexH(8, Lx + g, Cx - g, My); hexH(9, Cx + g, Rx - g, My);          // G1 G2
      hexV(11, Cx, Ty + g, My - g); hexV(14, Cx, My + g, By - g);        // I L
      const hw = ht * 0.8;
      const xl1 = Lx + ht + g, xl2 = Cx - ht - g, xr1 = Cx + ht + g, xr2 = Rx - ht - g;
      const yt1 = Ty + ht + g, yt2 = My - ht - g, yb1 = My + ht + g, yb2 = By - ht - g;
      diag(10, xl1, yt1, xl2, yt2, hw); diag(12, xr2, yt1, xr1, yt2, hw);   // H J
      diag(13, xr1, yb1, xr2, yb2, hw); diag(15, xl2, yb1, xl1, yb2, hw);   // K M
      const dpx = w + sp * 0.5, r = Math.min(ht * 1.1, sp * 0.45), p = [];
      for (let i = 0; i < 8; i++) { const a = (i + 0.5) * Math.PI / 4; p.push([dpx + Math.cos(a) * r, h - r + Math.sin(a) * r]); }
      addPolygon(S[16], p);
    }
  }
  function mix888(a, b, lv) {
    let r = 0;
    for (let sh = 0; sh <= 16; sh += 8) {
      const ca = (a >> sh) & 0xFF, cb = (b >> sh) & 0xFF;
      r |= (ca + Math.trunc((cb - ca) * lv / 16)) << sh;
    }
    return r >>> 0;
  }
  function blend565(bg, fg, cov) {
    const ch = sh => { const b = (bg >> sh) & 0xFF, f = (fg >> sh) & 0xFF; return b + Math.trunc((f - b) * cov / 16); };
    const r = ch(16), g = ch(8), b = ch(0);
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  // ------------------------------------------------------------ Gerätezustand (Textdisplay.ino)
  const BOARDS = D.boards;
  let boardKey = 's2';
  try { const b = localStorage.getItem(SAVE_KEY + 'board'); if (BOARDS[b]) boardKey = b; } catch (e) {}
  let LCD_W, LCD_H, fb, img, cv, cx2d;
  const seg = new Seg16();
  let cfg = loadSaved();
  let rowText = ['', ''], rowGapPx = 0, scrollPos = 0;
  let overlayText = '', overlayUntil = 0, countdownSec = 0;
  let hint = '', hintAt = 0;
  let bootAt = performance.now(), poweredAt = 0, offUntil = 0;
  let timeValid = false, timeSource = 'none', timeOffset = 0, ntpAt = 0;
  const millis = () => Math.floor(performance.now() - bootAt);

  // Sprache des Geräts (Display-Meldungen) wie in der Firmware: leer = noch nicht gewählt = Deutsch
  const L = (de, en) => cfg.lang === 'en' ? en : de;
  function defaults() { return JSON.parse(JSON.stringify(D.defaults)); }
  function loadSaved() {
    let c = defaults();
    try { const s = JSON.parse(localStorage.getItem(SAVE_KEY + 'cfg') || 'null'); if (s && typeof s === 'object') Object.assign(c, s); } catch (e) {}
    return c;
  }
  let saved = JSON.parse(JSON.stringify(cfg));
  function saveConfig() {
    saved = JSON.parse(JSON.stringify(cfg));
    try { localStorage.setItem(SAVE_KEY + 'cfg', JSON.stringify(saved)); } catch (e) {}
  }
  const charsMax = () => BOARDS[boardKey].charsMax;
  function constrain(v, lo, hi) { return Math.max(lo, Math.min(hi, v)); }
  function rng(k) { const r = D.ranges[k]; return [r[0], r[1] === 'CHARS_MAX' ? charsMax() : r[1]]; }
  function clampConfig() {
    cfg.text = upperText(cfg.text); cfg.text2 = upperText(cfg.text2);
    for (const k in D.ranges) { const [lo, hi] = rng(k); cfg[k] = constrain(cfg[k] | 0, lo, hi); }
    cfg.on &= 0xFFFFFF; cfg.bg &= 0xFFFFFF;
    cfg.text = limitBytes(cfg.text, D.maxLen); cfg.text2 = limitBytes(cfg.text2, D.maxLen);
  }
  function ghostColor() {
    let r = 0;
    for (let sh = 0; sh <= 16; sh += 8) {
      const b = (cfg.bg >> sh) & 0xFF, o = (cfg.on >> sh) & 0xFF;
      r |= (b + Math.trunc((o - b) * cfg.ghost / 100)) << sh;
    }
    return r >>> 0;
  }
  const clockDigits = () => cfg.chars >= 6 ? 6 : 4;
  const dateDigits = () => cfg.rows < 2 ? 0 : cfg.chars >= 8 ? 8 : cfg.chars >= 6 ? 6 : 4;
  const slots = () => cfg.clock ? Math.max(clockDigits(), dateDigits()) : cfg.chars;
  const colonGap = g => g.w * 0.3;
  const dateGaps = () => { const n = dateDigits(); return n === 0 ? 0 : n === 4 ? 1 : 2; };
  // Englisch: 12 Stunden, ab 8 Zeichen mit AM/PM dahinter (sonst ohne); Datum MM/DD/YY
  const ampmChars = () => cfg.lang === 'en' && cfg.chars >= 8 ? 2 : 0;
  function neededWidth(g) {
    if (!cfg.clock) return segTextWidth(g, cfg.chars);
    const n = clockDigits(), a = ampmChars();
    const t = segTextWidth(g, n + a) + (n / 2 - 1 + (a ? 1 : 0)) * colonGap(g);
    return Math.max(t, dateDigits() ? segTextWidth(g, dateDigits()) + dateGaps() * colonGap(g) : 0);
  }
  const rowGapFor = h => Math.max(3, Math.round(h * 0.18));
  function rowY(r) {
    const block = cfg.rows * seg.cellH + (cfg.rows - 1) * rowGapPx;
    return Math.trunc((LCD_H - block) / 2) + r * (seg.cellH + rowGapPx);
  }
  function layoutRows() {
    rowText[0] = toDisplayText(cfg.text);
    rowText[1] = cfg.rows > 1 ? toDisplayText(cfg.text2) : '';
  }
  const noText = () => !rowText[0] && !rowText[1];
  function applyConfig(geometryChanged) {
    clampConfig();
    if (geometryChanged) {
      let g = null;
      for (let h = LCD_H - 8; h >= 12; h--) {
        g = { h: h, w: f32(h * cfg.width / 100), t: Math.max(2, f32(h * cfg.thick / 100)), slant: f32(cfg.slant / 100) };
        const fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
        if (fitsH && neededWidth(g) <= LCD_W - 2) break;
      }
      seg.build(g);
      rowGapPx = cfg.rows > 1 ? rowGapFor(g.h) : 0;
    }
    seg.setColors(cfg.on, ghostColor(), cfg.bg);
    const r0 = rowText[0], r1 = rowText[1];
    layoutRows();
    if (r0 !== rowText[0] || r1 !== rowText[1] || geometryChanged) scrollPos = 0;
    look();
  }

  // ------------------------------------------------------------ Uhrzeit (Mitteleuropa wie TIMEZONE)
  const tzFmt = new Intl.DateTimeFormat('de-DE', { timeZone: 'Europe/Berlin', hourCycle: 'h23', year: 'numeric', month: '2-digit', day: '2-digit', hour: '2-digit', minute: '2-digit', second: '2-digit' });
  function localParts(ms) {
    const o = {};
    for (const p of tzFmt.formatToParts(new Date(ms))) o[p.type] = p.value;
    return o;
  }
  const deviceNow = () => Date.now() + timeOffset;
  const p2 = v => String(v % 100).padStart(2, '0');
  const clockX = w => w <= LCD_W ? Math.trunc((LCD_W - w) / 2) : LCD_W - w;
  function drawClock() {
    const g = seg.geo, nT = clockDigits(), nD = dateDigits(), colons = nT / 2 - 1, extra = Math.round(colonGap(g));
    const na = ampmChars(), en = cfg.lang === 'en';
    const y0 = rowY(0), x0 = clockX(seg.textWidth(nT + na) + (colons + (na ? 1 : 0)) * extra);
    let d = '--------', dt = '--------', colon, pm = false;
    if (timeValid) {
      const ms = deviceNow(), t = localParts(ms), y = nD === 8 ? t.year : t.year.slice(2);
      if (en) {
        const h = +t.hour; pm = h >= 12;
        d = String(h % 12 || 12).padStart(2, '0') + t.minute + t.second;
        dt = t.month + t.day + y;
      } else {
        d = t.hour + t.minute + t.second;
        dt = t.day + t.month + y;
      }
      colon = ms % 1000 < 500;
    } else {
      colon = millis() % 1000 < 500;
    }
    if (nD) {                    // wie die Firmware: gleiche Lücken wie die Uhrzeit, Punkte unten in der Lücke
      const dg = dateGaps(), xd = nD === nT ? x0 : clockX(seg.textWidth(nD) + dg * extra), y1 = rowY(1);
      for (let i = 0; i < nD; i++)
        seg.drawChar(fb, LCD_W, LCD_H, xd + i * seg.advance + Math.min(Math.floor(i / 2), dg) * extra, y1, segPattern(dt[i]) | ((nD === 4 && i === 3 && !en) ? S_DP : 0));
      for (let k = 0; k < dg; k++) {
        const cx = xd + (2 * k + 1) * seg.advance + k * extra + (g.w + seg.advance + extra) * 0.5;
        if (en) seg.drawSlash(fb, LCD_W, LCD_H, cx, y1, seg.advance - g.w + extra);
        else seg.drawBaseDot(fb, LCD_W, LCD_H, cx, y1, true);
      }
    }
    const ap = !timeValid ? '  ' : pm ? 'PM' : 'AM';
    for (let i = 0; i < nT + na; i++)
      seg.drawChar(fb, LCD_W, LCD_H, x0 + i * seg.advance + Math.floor(i / 2) * extra, y0,
        segPattern(i < nT ? d[i] : ap[i - nT]));
    for (let k = 0; k < colons; k++) seg.drawColon(fb, LCD_W, LCD_H, x0 + (2 * k + 1) * seg.advance + k * extra + (g.w + seg.advance + extra) * 0.5, y0, colon);
  }
  function fadeMix(f) {
    if (f >= 1) return 16;
    if (f <= 0) return 0;
    return Math.trunc(f * f * (3 - 2 * f) * 16 + 0.5);
  }
  function drawRow(txt, y0) {
    const n = txt.length, chars = slots();
    if (n <= chars) {
      const x = Math.trunc((LCD_W - seg.textWidth(n)) / 2);
      for (let i = 0; i < n; i++) seg.drawChar(fb, LCD_W, LCD_H, x + i * seg.advance, y0, segPattern(txt[i]));
      return;
    }
    const L = n + cfg.gap, period = 1 / cfg.speed, pos = scrollPos % (L * period);
    const start = Math.min(L - 1, Math.floor(pos / period));
    const fade = Math.min(cfg.fade / 1000, period * 0.5);
    const mix = fade > 0 ? fadeMix((pos - start * period) / fade) : 16;
    const at = i => { const idx = ((i % L) + L) % L; return segPattern(idx < n ? txt[idx] : ' '); };
    const x0 = Math.trunc((LCD_W - seg.textWidth(chars)) / 2);
    for (let p = 0; p < chars; p++) seg.drawCharFade(fb, LCD_W, LCD_H, x0 + p * seg.advance, y0, at(start + p - 1), at(start + p), mix);
  }
  function networkInfo() {
    let s = L('WLAN ', 'WIFI ') + cfg.apSsid;
    if (cfg.apPass) s += ' PW ' + cfg.apPass;
    s += ' IP ' + AP_IP;
    if (cfg.ssid && timeSource === 'ntp') s += L(' HEIMNETZ IP ', ' HOME IP ') + STA_IP;
    return s;
  }
  function showOverlay(text, ms) { overlayText = toDisplayText(text); overlayUntil = millis() + ms; scrollPos = 0; }
  function renderFrame(dt) {
    if (noText() && (!hint || millis() - hintAt > 5000)) {
      const h = toDisplayText(networkInfo());
      if (h !== hint) { hint = h; scrollPos = 0; }
      hintAt = millis();
    }
    const ovl = overlayUntil && millis() < overlayUntil;
    const txt = ovl ? overlayText : (noText() ? hint : rowText[0]);
    if (overlayUntil && millis() >= overlayUntil) { overlayUntil = 0; scrollPos = 0; }
    fb.fill(seg.bg);
    if (countdownSec > 0) {
      seg.drawChar(fb, LCD_W, LCD_H, Math.trunc((LCD_W - seg.textWidth(1)) / 2), Math.trunc((LCD_H - seg.cellH) / 2), segPattern(String(countdownSec)));
      return;
    }
    if (cfg.clock && !ovl) { drawClock(); return; }
    scrollPos += dt;
    const special = overlayUntil || noText();
    const ip = txt.indexOf(' IP ');
    if (cfg.rows > 1 && !special) { for (let r = 0; r < 2; r++) drawRow(rowText[r], rowY(r)); }
    else if (cfg.rows > 1 && ip > 0) { drawRow(txt.slice(0, ip), rowY(0)); drawRow(txt.slice(ip + 1), rowY(1)); }   // WLAN-Hinweis zweizeilig
    else drawRow(txt, Math.trunc((LCD_H - seg.cellH) / 2));
  }

  // ------------------------------------------------------------ BOOT-Taste (pollButton)
  const BT = { CLICK_MAX_MS: 400, DOUBLECLICK_MS: 400, LONGPRESS_MS: 5000, COUNTDOWN_MS: 3000 };
  for (const k in BT) if (D.defines[k]) BT[k] = D.defines[k];
  const btn = { down: false, pressStart: 0, longFired: false, clicks: 0, firstRelease: 0 };
  function bootPress(down) {
    if (offUntil) return;
    const now = millis();
    if (down === btn.down) return;
    btn.down = down;
    if (down) { btn.pressStart = now; btn.longFired = false; return; }
    countdownSec = 0;
    if (!btn.longFired && now - btn.pressStart <= BT.CLICK_MAX_MS) {
      btn.clicks++; btn.firstRelease = now;
      if (btn.clicks >= 2) { btn.clicks = 0; onDoubleClick(); }
    } else btn.clicks = 0;
  }
  function pollButton() {
    const now = millis();
    if (btn.down && !btn.longFired) {
      const held = now - btn.pressStart;
      if (held >= BT.LONGPRESS_MS) { btn.longFired = true; countdownSec = 0; btn.clicks = 0; onLongPress(); }
      else if (held >= BT.LONGPRESS_MS - BT.COUNTDOWN_MS) countdownSec = Math.trunc((BT.LONGPRESS_MS - held + 999) / 1000);
    }
    if (btn.clicks === 1 && !btn.down && now - btn.firstRelease > BT.DOUBLECLICK_MS) { btn.clicks = 0; onSingleClick(); }
  }
  function onSingleClick() { cfg.flip = !cfg.flip; applyConfig(false); saveConfig(); log(T('BOOT 1×: Anzeige gedreht', 'BOOT 1×: display rotated')); }
  function onDoubleClick() {
    if (overlayUntil) { overlayUntil = 0; scrollPos = 0; }
    else showOverlay(networkInfo(), 30000);
    log(T('BOOT 2×: WLAN-Info', 'BOOT 2×: Wi-Fi info'));
  }
  function onLongPress() {
    cfg.apPass = ''; saveConfig();
    showOverlay(L('WLAN-Passwort zurueckgesetzt - Hotspot ', 'Wi-Fi password reset - hotspot ') + cfg.apSsid + L(' ohne Passwort', ' without password'), 20000);
    log(T('BOOT 5 s: Hotspot-Passwort gelöscht', 'BOOT 5 s: hotspot password cleared'));
  }

  // ------------------------------------------------------------ Start / Neustart
  // initial: Seite wurde geöffnet, das Gerät läuft schon eine Weile (Uhrzeit mit Heimnetz also schon da)
  function boot(initial) {
    const b = BOARDS[boardKey];
    LCD_W = b.w; LCD_H = b.h;
    fb = new Uint16Array(LCD_W * LCD_H);
    cv.width = LCD_W; cv.height = LCD_H;
    img = cx2d.createImageData(LCD_W, LCD_H);
    cfg = JSON.parse(JSON.stringify(saved));    // nicht gespeicherte Vorschau geht beim Neustart verloren
    overlayUntil = 0; countdownSec = 0; hint = ''; scrollPos = 0; rowText = ['', ''];
    Object.assign(btn, { down: false, clicks: 0, longFired: false });
    bootAt = performance.now();
    timeValid = false; timeSource = 'none'; timeOffset = 0;
    ntpAt = cfg.ssid ? (initial ? 1 : millis() + 2500) : 0;   // mit Heimnetz: Uhrzeit aus dem Internet
    applyConfig(true);
  }
  function restart(delay) {
    offUntil = performance.now() + delay + 1200;
    setTimeout(() => { boot(); }, delay + 1200);
    dark(true);
  }
  function dark(on) { cv.style.visibility = on ? 'hidden' : ''; }

  // ------------------------------------------------------------ Bild ausgeben
  function look() {
    if (!cv) return;
    cv.style.transform = cfg.flip === D.defaults.flip ? '' : 'rotate(180deg)';
    cv.style.filter = 'brightness(' + (cfg.bright / 100) + ')';
  }
  function push() {
    const p = img.data;
    for (let i = 0, j = 0; i < fb.length; i++, j += 4) {
      const c = fb[i], r = c >> 11, g = (c >> 5) & 63, b = c & 31;
      p[j] = (r << 3) | (r >> 2); p[j + 1] = (g << 2) | (g >> 4); p[j + 2] = (b << 3) | (b >> 2); p[j + 3] = 255;
    }
    cx2d.putImageData(img, 0, 0);
  }
  let last = 0;
  function frame(ts) {
    const dt = last ? Math.min(0.25, (ts - last) / 1000) : 0;
    last = ts;
    if (offUntil && ts >= offUntil) { offUntil = 0; dark(false); }
    if (!offUntil) {
      if (ntpAt && millis() >= ntpAt) { ntpAt = 0; timeValid = true; timeSource = 'ntp'; timeOffset = 0; hint = ''; }
      pollButton();
      renderFrame(dt);
      push();
    }
    requestAnimationFrame(frame);
  }

  // ------------------------------------------------------------ Schnittstellen (/api/…)
  const toInt = v => { const n = parseInt(v, 10); return isNaN(n) ? 0 : n; };
  const parseColor = s => (parseInt(String(s).trim().replace(/^#/, ''), 16) || 0) & 0xFFFFFF;
  const reply = (status, body, type) => new Response(body, { status: status, headers: { 'Content-Type': type || 'text/plain' } });
  function getConfig() {
    const b = BOARDS[boardKey];
    return JSON.stringify({
      text: cfg.text, text2: cfg.text2, on: cfg.on, bg: cfg.bg, ghost: cfg.ghost, chars: cfg.chars, charsmax: b.charsMax, rows: cfg.rows,
      width: cfg.width, thick: cfg.thick, slant: cfg.slant, bright: cfg.bright, speed: cfg.speed, gap: cfg.gap, fade: cfg.fade,
      flip: cfg.flip, clock: cfg.clock, tsrc: timeValid ? timeSource : 'none', now: Math.floor(deviceNow() / 1000), board: b.name,
      ssid: cfg.ssid, apssid: cfg.apSsid, apopen: !cfg.apPass, apip: AP_IP, lang: cfg.lang || '', staip: cfg.ssid && timeSource === 'ntp' ? STA_IP : ''
    });
  }
  const NUM = ['ghost', 'chars', 'rows', 'width', 'thick', 'slant', 'bright', 'speed', 'gap', 'fade'];
  function postConfig(a) {
    const o = { chars: cfg.chars, rows: cfg.rows, width: cfg.width, thick: cfg.thick, slant: cfg.slant, clock: cfg.clock };
    if (a.has('text')) cfg.text = a.get('text');
    if (a.has('text2')) cfg.text2 = a.get('text2');
    if (a.has('on')) cfg.on = parseColor(a.get('on'));
    if (a.has('bg')) cfg.bg = parseColor(a.get('bg'));
    for (const k of NUM) if (a.has(k)) cfg[k] = toInt(a.get(k));
    if (a.has('flip')) cfg.flip = a.get('flip') === '1';
    if (a.has('clock')) cfg.clock = a.get('clock') === '1';
    clampConfig();
    const geo = Object.keys(o).some(k => o[k] !== cfg[k]);
    applyConfig(geo);
    if (!a.has('live')) { saveConfig(); log(T('Einstellungen gespeichert', 'Settings saved')); }
    return reply(200, 'OK');
  }
  function postDefaults() {
    const d = defaults();
    for (const k of ['text', 'text2', 'ssid', 'pass', 'apSsid', 'apPass', 'clock', 'lang']) d[k] = cfg[k];
    cfg = d; applyConfig(true); saveConfig();
    log(T('Darstellung auf Standard zurückgesetzt', 'Look reset to defaults'));
    return reply(200, 'OK');
  }
  function postTime(a) {
    const ms = Number(a.get('t'));
    if (!(ms >= 1.7e12)) return reply(400, 'time');
    timeValid = true; timeSource = 'manual'; timeOffset = ms - Date.now();
    log(T('Uhrzeit vom Browser übernommen', 'Time taken from the browser'));
    return reply(200, 'OK');
  }
  function postWifi(a) {
    const apPass = a.get('appass') || '', apOpen = a.get('apopen') === '1';
    if (!apOpen && apPass.length > 0 && apPass.length < 8) return reply(400, 'pw_short');
    if (!apOpen && !apPass && !cfg.apPass) return reply(400, 'pw_missing');
    cfg.ssid = a.get('ssid') || '';
    if (a.get('pass')) cfg.pass = a.get('pass');
    if (!cfg.ssid) cfg.pass = '';
    if (a.get('apssid')) cfg.apSsid = a.get('apssid');
    if (apOpen) cfg.apPass = ''; else if (apPass) cfg.apPass = apPass;
    saveConfig();
    log(T('WLAN gespeichert, Display startet neu', 'Wi-Fi saved, display restarts'));
    restart(1500);
    return reply(200, 'OK');
  }
  function postLang(a) {
    const l = a.get('lang');
    if (l !== 'de' && l !== 'en') return reply(400, 'lang');
    // wie die Firmware: nur die Sprache speichern, ungespeicherte Vorschau bleibt ungespeichert
    const was = cfg.lang;
    cfg.lang = l; saved.lang = l;
    if (was !== l) applyConfig(true);   // Uhr: englisch mit AM/PM, also andere Breite
    try { localStorage.setItem(SAVE_KEY + 'cfg', JSON.stringify(saved)); } catch (e) {}
    return reply(200, 'OK');
  }
  // Wird von der Einstellungsseite im Rahmen aufgerufen (statt fetch)
  function api(url, opt) {
    opt = opt || {};
    const method = (opt.method || 'GET').toUpperCase(), path = String(url).replace(/^https?:\/\/[^/]+/, '').split('?')[0];
    const a = new URLSearchParams(opt.body ? String(opt.body) : '');
    return new Promise((resolve, reject) => {
      setTimeout(() => {
        if (offUntil) { reject(new TypeError('Failed to fetch')); return; }   // Gerät startet gerade neu
        if (path === '/api/config' && method === 'GET') resolve(reply(200, getConfig(), 'application/json'));
        else if (path === '/api/config' && method === 'POST') resolve(postConfig(a));
        else if (path === '/api/defaults' && method === 'POST') resolve(postDefaults());
        else if (path === '/api/time' && method === 'POST') resolve(postTime(a));
        else if (path === '/api/wifi' && method === 'POST') resolve(postWifi(a));
        else if (path === '/api/lang' && method === 'POST') resolve(postLang(a));
        else resolve(reply(404, 'Nicht gefunden'));
      }, 40 + Math.random() * 60);
    });
  }

  // ------------------------------------------------------------ Seite
  const $ = id => document.getElementById(id);
  const T = (de, en) => document.documentElement.lang === 'en' ? en : de;
  function log(msg) {
    const el = $('evt');
    if (!el) return;
    el.textContent = msg;
    el.classList.remove('show'); void el.offsetWidth; el.classList.add('show');
  }
  // Werte der Einstellungsseite neu holen (wie neu öffnen): load() der Seite aus webpage.h
  function loadPage() { if (typeof window.load === 'function') window.load(); }
  function setBoard(k, initial) {
    boardKey = k;
    try { localStorage.setItem(SAVE_KEY + 'board', k); } catch (e) {}
    $('boardBtn').innerHTML = boardItem(k);
    document.querySelectorAll('#boardList li').forEach(li => li.setAttribute('aria-selected', li.dataset.v === k ? 'true' : 'false'));
    document.documentElement.dataset.board = k;
    clampSaved();
    boot(initial);
    if (initial && cfg.ssid) { ntpAt = 0; timeValid = true; timeSource = 'ntp'; }
    if (!initial) loadPage();   // beim Öffnen holt sich die Seite ihre Werte selbst
  }
  // Zweizeiliger Eintrag: Board-Name, darunter Auflösung und Zeichen je Zeile
  function boardItem(k) {
    const B = BOARDS[k], px = B.w + ' × ' + B.h;
    return '<span class="ddn">' + B.name + '</span><span class="ddi"><span data-l="de">' + px + ' Pixel, bis zu ' + B.charsMax +
      ' Zeichen je Zeile</span><span data-l="en">' + px + ' pixels, up to ' + B.charsMax + ' characters per row</span></span>';
  }
  // Auswahlliste (listbox) statt <select>: dort kann ein Eintrag nur einzeilig sein
  function boardDropdown() {
    const btn = $('boardBtn'), list = $('boardList'), keys = Object.keys(BOARDS);
    keys.forEach(k => {
      const li = document.createElement('li');
      li.id = 'board_' + k; li.dataset.v = k; li.setAttribute('role', 'option'); li.innerHTML = boardItem(k);
      li.addEventListener('click', () => pick(k));
      list.appendChild(li);
    });
    let act = 0;
    const items = () => [...list.children];
    function mark(i) {
      act = (i + keys.length) % keys.length;
      items().forEach((li, j) => li.classList.toggle('act', j === act));
      list.setAttribute('aria-activedescendant', items()[act].id);
    }
    function open(o) {
      list.hidden = !o; btn.setAttribute('aria-expanded', o);
      if (o) { mark(Math.max(0, keys.indexOf(boardKey))); list.focus(); }
    }
    function pick(k) { open(false); btn.focus(); if (k !== boardKey) setBoard(k); }
    btn.addEventListener('click', () => open(list.hidden));
    btn.addEventListener('keydown', e => { if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); open(true); } });
    list.addEventListener('keydown', e => {
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); mark(act + (e.key === 'ArrowDown' ? 1 : -1)); }
      else if (e.key === 'Home' || e.key === 'End') { e.preventDefault(); mark(e.key === 'Home' ? 0 : keys.length - 1); }
      else if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); pick(keys[act]); }
      else if (e.key === 'Escape') { e.preventDefault(); open(false); btn.focus(); }
      else if (e.key === 'Tab') open(false);
    });
    document.addEventListener('pointerdown', e => { if (!list.hidden && !$('boardDd').contains(e.target)) open(false); });
  }
  function clampSaved() {
    const [lo, hi] = rng('chars');
    saved.chars = constrain(saved.chars, lo, hi);
  }

  window.TD = { api: api };
  document.addEventListener('DOMContentLoaded', () => {
    cv = $('lcd'); cx2d = cv.getContext('2d');
    // Board-Auswahl aus den Board-Daten der Firmware (weitere Boards kommen so von selbst dazu)
    boardDropdown();
    const bb = $('bootBtn');
    const up = e => { if (e) e.preventDefault(); bootPress(false); bb.classList.remove('down'); };
    bb.addEventListener('pointerdown', e => { e.preventDefault(); bb.setPointerCapture && bb.setPointerCapture(e.pointerId); bootPress(true); bb.classList.add('down'); });
    bb.addEventListener('pointerup', up); bb.addEventListener('pointercancel', up);
    bb.addEventListener('keydown', e => { if ((e.key === ' ' || e.key === 'Enter') && !e.repeat) { e.preventDefault(); bootPress(true); bb.classList.add('down'); } });
    bb.addEventListener('keyup', e => { if (e.key === ' ' || e.key === 'Enter') up(e); });
    bb.addEventListener('contextmenu', e => e.preventDefault());
    $('rstBtn').addEventListener('click', () => { log(T('RESET: Neustart', 'RESET: restart')); restart(0); });
    $('wipeBtn').addEventListener('click', () => {
      if (!confirm(T('Demo zurücksetzen? Alle hier gespeicherten Einstellungen werden gelöscht.', 'Reset the demo? All settings saved here are deleted.'))) return;
      try { localStorage.removeItem(SAVE_KEY + 'cfg'); } catch (e) {}
      saved = defaults(); clampSaved(); boot(); loadPage();
    });
    setBoard(boardKey, true);
    requestAnimationFrame(frame);
  });
})();
