# Textdisplay

Firmware für das **Waveshare ESP32-S2-LCD-0.96** (ESP32-S2, 0,96″ IPS-LCD 160×80, ST7735S).
Sie zeigt einen frei einstellbaren Text im Stil einer **16-Segment-Anzeige**. Der Standardtext ist
**„Hallo Welt“**. Ist der Text zu lang für das Display, läuft er als Lauftext durch und
beginnt nach einem einstellbaren Abstand von vorn.

![Vorschau](vorschau.png)

> **Nur den Text ändern?** Dafür gibt es die einfache Schritt-für-Schritt-[ANLEITUNG](ANLEITUNG.md).

## Bedienung

### Weboberfläche (empfohlen)
1. Das Display startet einen eigenen WLAN-Hotspot:
   **SSID `Textdisplay`**, **Passwort `textdisplay`**.
2. Mit dem Handy verbinden. Die Einstellungsseite öffnet sich meist automatisch (Captive Portal),
   sonst im Browser **http://192.168.4.1** aufrufen.
3. Dort lassen sich Text, Farben, Zeichengröße, Breite, Strichstärke, Schrägstellung, Helligkeit,
   Lauftext-Tempo, Abstand und Drehung einstellen. Schieberegler wirken sofort, **Speichern**
   übernimmt die Einstellungen dauerhaft.
4. Optional kann im Abschnitt *WLAN* ein Heimnetz eingetragen werden. Das Display ist dann
   zusätzlich unter **http://textdisplay.local** (bzw. seiner IP-Adresse) erreichbar.

**BOOT-Taste:**
- **einmal drücken:** Schrift um 180° drehen (bleibt gespeichert)
- **zweimal schnell drücken (Doppelklick):** Hotspot-Name, Passwort und IP-Adressen als Lauftext anzeigen. Ein erneuter Doppelklick blendet die Info wieder aus, sonst verschwindet sie nach 30 Sekunden.

### Serielle Konsole (USB, 115200 Baud)
z. B. Arduino Serial Monitor oder `pio device monitor`. Befehle (`hilfe` zeigt alle):

| Befehl | Wirkung |
|---|---|
| `text Frohe Weihnachten!` | Text setzen |
| `farbe FF2000` / `aus 2A0804` / `hintergrund 000000` | Farben (Leuchtend / unbeleuchtet / Hintergrund) |
| `ghost 0` | unbeleuchtete Segmente ausblenden |
| `hoehe 64`, `breite 66`, `staerke 9`, `schraeg 8` | Schriftgeometrie |
| `hell 80`, `tempo 50`, `abstand 60` | Helligkeit, Lauftext-Tempo, Abstand vor Neustart |
| `drehen 1` | Anzeige um 180° drehen |
| `bgr 0` | falls Rot und Blau vertauscht erscheinen |
| `wlan <SSID> <Passwort>` | mit Heimnetz verbinden |
| `hotspot <SSID> <Passwort>` | eigenen Hotspot ändern |
| `info`, `reset`, `neustart` | Status, Werkseinstellungen, Neustart |

**Welche Zeichen gehen?** Buchstaben (immer als Großbuchstaben), Ziffern, Leerzeichen und
`! " # $ % & ' ( ) * + , - . / < = > ? [ \ ] ^ _ { | }`.
- Umlaute werden als ae/oe/ue geschrieben, ß als ss und € als EUR, weil eine 16-Segment-Anzeige
  keine Punkte über Buchstaben hat. Bei Buchstaben mit Akzent fällt der Akzent einfach weg (é → e).
- Alle anderen Zeichen (z. B. Emojis, `:` `;` `@` `~`) werden **aus dem Text entfernt**, dabei
  entstehende doppelte Leerzeichen werden zusammengefasst.

## Flashen

### PlatformIO
```
pio run -t upload
pio device monitor
```

### Arduino IDE
- Boardpaket **esp32 by Espressif** installieren
- Ordner `Textdisplay/` öffnen (`Textdisplay.ino`)
- Board: **ESP32S2 Dev Module**, *USB CDC On Boot*: **Enabled**, Flash: 4 MB
- Hochladen

**Beim ersten Flashen** (oder wenn der Upload nicht startet): **BOOT** gedrückt halten, kurz **RESET**
drücken, dann BOOT loslassen. Das Board ist danach im Download-Modus. Nach dem Upload einmal
**RESET** drücken.

## Hardware / Pins

| Signal | GPIO |
|---|---|
| LCD SCK | 10 |
| LCD MOSI | 11 |
| LCD CS | 9 |
| LCD DC | 18 |
| LCD RST | 21 |
| LCD Hintergrundbeleuchtung | 45 |
| BOOT-Taste | 0 |

## Projektstruktur
- `Textdisplay/Textdisplay.ino`: Hauptprogramm (WLAN, Webserver, Konsole, Lauftext)
- `Textdisplay/seg16.h`: 16-Segment-Zeichensatz und Renderer mit Kantenglättung
- `Textdisplay/st7735.h`: schlanker Display-Treiber (ohne externe Bibliotheken)
- `Textdisplay/webpage.h`: Weboberfläche
