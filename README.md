# Textdisplay

Firmware für das **Waveshare ESP32-S2-LCD-0.96** (ESP32-S2, 0,96″ IPS-LCD 160×80, ST7735S).
Sie zeigt einen frei einstellbaren Text im Stil einer **16-Segment-Anzeige**. Der Text wird dauerhaft
gespeichert. Ist er zu lang für das Display, läuft er als Lauftext durch und beginnt nach einem
einstellbaren Abstand von vorn. Solange noch kein Text gespeichert ist, zeigt das Display den
WLAN-Namen und die Adresse der Einstellungsseite an.

![Vorschau](vorschau.png)

> **Nur den Text ändern?** Dafür gibt es die einfache Schritt-für-Schritt-[ANLEITUNG](ANLEITUNG.md)
> und eine **Kurzanleitung zum Ausdrucken** (eine DIN-A4-Seite mit Bildern): [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf).

## Bedienung

### Weboberfläche (empfohlen)
1. Das Display startet einen eigenen WLAN-Hotspot:
   **SSID `Textdisplay`**, in der **Standardeinstellung ohne Passwort**.
   Ein Passwort (min. 8 Zeichen) lässt sich im Abschnitt *WLAN* der Weboberfläche festlegen:
   Haken bei „Hotspot ohne Passwort“ entfernen, Passwort eingeben, „WLAN speichern & neu starten“.
   Haken wieder setzen = zurück zum offenen Hotspot. Auch `reset` in der Konsole stellt den
   Standard (offen) wieder her.
2. Mit dem Handy verbinden. Die Einstellungsseite öffnet sich meist automatisch (Captive Portal),
   sonst im Browser **http://192.168.4.1** aufrufen.
3. Dort lassen sich Text, Farben, Zeichengröße, Breite, Strichstärke, Schrägstellung, Helligkeit,
   Lauftext-Tempo, Abstand und Drehung einstellen. Schieberegler wirken sofort, **Speichern**
   übernimmt die Einstellungen dauerhaft.
4. Optional kann im Abschnitt *WLAN* ein Heimnetz eingetragen werden. Das Display ist dann
   zusätzlich unter **http://textdisplay.local** (bzw. seiner IP-Adresse) erreichbar.

**BOOT-Taste:**
- **einmal drücken:** Schrift um 180° drehen (bleibt gespeichert)
- **zweimal schnell drücken (Doppelklick):** Hotspot-Name, ggf. Passwort und IP-Adressen als Lauftext anzeigen. Ein erneuter Doppelklick blendet die Info wieder aus, sonst verschwindet sie nach 30 Sekunden.
- **5 Sekunden gedrückt halten:** WLAN-Passwort des Hotspots zurücksetzen (Hotspot wieder ohne Passwort).
  In den letzten 3 Sekunden zählt das Display 3 – 2 – 1 herunter, Loslassen vorher bricht ab. Name des Hotspots
  und alle anderen Einstellungen bleiben erhalten.

### Serielle Konsole (USB, 115200 Baud)
z. B. Arduino Serial Monitor oder `pio device monitor`.

**Text ändern:** einfach den Text eintippen und Enter drücken, z. B. `Hallo Welt`. Er wird sofort
angezeigt und gespeichert.

Eine Zeile gilt nur als Befehl, wenn sie mit einem **klein geschriebenen** Befehlswort beginnt und
die Angabe dahinter passt (Zahl, Farbcode bzw. nichts). `aus der Ferne` oder `hell und klar` werden
also als Text angezeigt, `hell 50` stellt die Helligkeit ein. Soll ein Text genau wie ein Befehl
aussehen, `text` davorschreiben (z. B. `text info`). `hilfe` zeigt alle Befehle.

| Befehl | Wirkung |
|---|---|
| `Hallo Welt` | Text setzen (alles, was kein Befehl ist) |
| `text <Text>` | Text setzen, auch wenn er wie ein Befehl aussieht |
| `farbe FF2000` / `aus 2A0804` / `hintergrund 000000` | Farben (Leuchtend / unbeleuchtet / Hintergrund) |
| `ghost 0` | unbeleuchtete Segmente ausblenden |
| `hoehe 64`, `breite 66`, `staerke 9`, `schraeg 8` | Schriftgeometrie |
| `hell 80`, `tempo 50`, `abstand 60` | Helligkeit, Lauftext-Tempo, Abstand vor Neustart |
| `drehen 1` | Anzeige um 180° drehen |
| `bgr 0` | falls Rot und Blau vertauscht erscheinen |
| `wlan <SSID> <Passwort>` | mit Heimnetz verbinden (`wlan` allein: Heimnetz entfernen) |
| `hotspot <SSID> [Passwort]` | eigenen Hotspot ändern (ohne Passwort = offen) |
| `info`, `reset`, `neustart` | Status, Werkseinstellungen, Neustart |

**Welche Zeichen gehen?** Buchstaben (immer als Großbuchstaben), Ziffern, Leerzeichen und
`! " # $ % & ' ( ) * + , - . / < = > ? [ \ ] ^ _ { | }`.
- Umlaute werden als ae/oe/ue geschrieben, ß als ss und € als EUR, weil eine 16-Segment-Anzeige
  keine Punkte über Buchstaben hat. Bei Buchstaben mit Akzent fällt der Akzent einfach weg (é → e).
- Alle anderen Zeichen (z. B. Emojis, `:` `;` `@` `~`) werden **aus dem Text entfernt**, dabei
  entstehende doppelte Leerzeichen werden zusammengefasst.

## Flashen

Ausführlich in **[FLASHEN.md](FLASHEN.md)**. Kurz zusammengefasst:
- **Webbrowser** (Chrome/Edge): `textdisplay.bin` aus **Releases → latest** mit dem
  [Espressif Web-Flasher](https://espressif.github.io/esptool-js/) an Adresse `0x0` schreiben,
  oder die Flash-Seite des Projekts nutzen, falls GitHub Pages aktiviert ist.
- **Arduino IDE:** ZIP herunterladen (Release `Textdisplay-Arduino.zip` oder *Code → Download ZIP*),
  `Textdisplay/Textdisplay.ino` öffnen, Board **ESP32S2 Dev Module**, *USB CDC On Boot*: **Enabled**.
- **PlatformIO:** `pio run -t upload`

**Beim ersten Flashen:** **BOOT** gedrückt halten, kurz **RESET** drücken, dann BOOT loslassen.
Nach dem Flashen einmal **RESET** drücken.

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
- `merge_bin.py`: erzeugt beim Build die Komplett-Firmware `textdisplay.bin`
- `web/`: Flash-Webseite (ESP Web Tools)
- `docs/Anleitung-A4.pdf`: Kurzanleitung zum Ausdrucken (Quelle: `docs/anleitung-a4/anleitung.html`,
  im Browser öffnen und als PDF drucken: A4, Ränder „Keine“, Hintergrundgrafiken an)
- `.github/workflows/firmware.yml`: automatischer Build und Release
