# Textdisplay

Firmware für das **Waveshare ESP32-S2-LCD-0.96** (ESP32-S2, 0,96″ IPS-LCD 160×80, ST7735S).
Sie zeigt einen frei einstellbaren Text im Stil einer **16-Segment-Anzeige**. Der Text wird dauerhaft
gespeichert. Ist er zu lang für das Display, läuft er wie bei einer echten Segmentanzeige zeichenweise und ohne Pause durch; nach einigen
einstellbaren Leerstellen (Standard 3) folgt wieder der Textanfang. Jeder Schritt wird kurz überblendet
(einstellbar, auch abschaltbar). Solange noch kein Text gespeichert ist, zeigt das Display den
WLAN-Namen und die Adresse der Einstellungsseite an.

![Vorschau](vorschau.png)

> **Nur den Text ändern?** Dafür gibt es die einfache Schritt-für-Schritt-[ANLEITUNG](ANLEITUNG.md)
> und eine **Kurzanleitung zum Ausdrucken** (ein DIN-A4-Blatt, beidseitig, mit Bildern): [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf).

## Bedienung

### Weboberfläche (empfohlen)
1. Das Display startet einen eigenen WLAN-Hotspot:
   **SSID `Textdisplay`**, in der **Standardeinstellung ohne Passwort**.
   Ein Passwort (min. 8 Zeichen) lässt sich im Abschnitt *WLAN* der Weboberfläche festlegen:
   Haken bei „Hotspot ohne Passwort“ entfernen, Passwort eingeben, „WLAN speichern & neu starten“.
   Haken wieder setzen = zurück zum offenen Hotspot. Auch `/reset` in der Konsole stellt den
   Standard (offen) wieder her.
2. Mit dem Handy verbinden. Die Einstellungsseite öffnet sich meist automatisch (Captive Portal),
   sonst im Browser **http://192.168.4.1** aufrufen.
3. Dort lassen sich Text, Farben, Zeichengröße, Breite, Strichstärke, Schrägstellung, Helligkeit,
   Lauftext-Tempo, Abstand, Überblendung und Drehung einstellen. Schieberegler wirken sofort, **Speichern**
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

**Befehle beginnen mit `/`**, z. B. `/brightness 50`. Groß-/Kleinschreibung ist bei Befehlen egal.
Ein unbekannter Befehl oder eine falsche Angabe ergibt eine Fehlermeldung, der Text bleibt
unverändert. `/help` zeigt alle Befehle.

| Eingabe | Wirkung | Werte | Standard |
|---|---|---|---|
| `Hallo Welt` | Text setzen (alles ohne `/` am Anfang) | max. 200 Zeichen | – |
| `/text <Text>` | Text setzen, der selbst mit `/` beginnt; `/text` allein löscht den Text | max. 200 Zeichen | – |
| `/color <RRGGBB>` | Leuchtfarbe, z. B. `/color 2060FF`; setzt die unbeleuchteten Segmente automatisch auf dieselbe Farbe in sehr dunkel (1/16) | Hex-Farbe | `FF3010` |
| `/off <RRGGBB>` | Farbe der unbeleuchteten Segmente (nach `/color` von Hand anpassbar) | Hex-Farbe | `100301` |
| `/background <RRGGBB>` | Hintergrundfarbe | Hex-Farbe | `000000` |
| `/ghost <0\|1>` | unbeleuchtete Segmente anzeigen | 0 / 1 | `1` |
| `/chars <3\|4\|5>` | so viele Zeichen passen aufs Display (bestimmt die Schriftgröße) | 3 – 5 | `4` |
| `/width <n>` | Zeichenbreite in % der Höhe | 30 – 90 | `66` |
| `/thickness <n>` | Strichstärke in % der Höhe | 5 – 20 | `9` |
| `/slant <n>` | Schrägstellung in % | 0 – 30 | `8` |
| `/brightness <n>` | Helligkeit in % | 5 – 100 | `80` |
| `/speed <n>` | Lauftext-Geschwindigkeit in Zeichen pro Sekunde | 1 – 10 | `3` |
| `/gap <n>` | Leerstellen, bevor der Lauftext neu beginnt | 0 – 10 | `3` |
| `/fade <n>` | Überblendung je Lauftext-Schritt in ms, `0` = aus (höchstens die halbe Schrittdauer) | 0 – 500 | `150` |
| `/flip <0\|1>` | Anzeige um 180° drehen | 0 / 1 | `1` |
| `/wifi <SSID> [Passwort]` | mit Heimnetz verbinden, danach Neustart; `/wifi` allein entfernt das Heimnetz | | – |
| `/hotspot <SSID> [Passwort]` | eigenen Hotspot einstellen, danach Neustart; ohne Passwort offen | Passwort min. 8 Zeichen | `Textdisplay`, offen |
| `/info` | aktuelle Einstellungen und Netzwerk anzeigen | | |
| `/defaults` | Darstellung auf Standard zurücksetzen; Text und WLAN bleiben | | |
| `/reset` | Werkseinstellungen (alles, auch Text und WLAN), danach Neustart | | |
| `/restart` | Controller neu starten | | |
| `/help` oder `/?` | alle Befehle anzeigen | | |

Zahlen außerhalb des Bereichs werden auf den nächsten erlaubten Wert gesetzt. Alle Änderungen
werden sofort angezeigt und gespeichert.

**Welche Zeichen gehen?** Der Text wird in Großbuchstaben gespeichert (auch Ä/Ö/Ü; ß wird zu SS).
Angezeigt werden Buchstaben, Ziffern, Leerzeichen und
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
- `docs/Anleitung-A4.pdf`: Anleitung zum Ausdrucken (2 Seiten, beidseitig) (Quelle: `docs/anleitung-a4/anleitung.html`,
  im Browser öffnen und als PDF drucken: A4, Ränder „Keine“, Hintergrundgrafiken an)
- `docs/anleitung-a4/fonts/`: Schrift Raleway für die Anleitung (SIL Open Font License, siehe `OFL.txt`)
- `.github/workflows/firmware.yml`: automatischer Build und Release
