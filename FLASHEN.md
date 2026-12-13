# Firmware auf das Board laden (Flashen)

Es gibt drei Wege. Für die meisten ist **Weg A (Webbrowser)** der einfachste.

Die Firmware gibt es für zwei Boards:

| Board | Datei | Hinweis |
|---|---|---|
| **Waveshare ESP32-S2-LCD-0.96** | `textdisplay.bin` | Standard |
| **LILYGO T-Display-S3** | `textdisplay-t-display-s3.bin` | Reset-Taste heißt dort **RST** |

> **Download-Modus:** Bei der ersten Installation, und immer wenn ein Upload nicht startet,
> muss das Board im Download-Modus sein:
> **BOOT** gedrückt halten → kurz **RESET** drücken → **BOOT** loslassen.
> Das Display bleibt dann dunkel. Nach dem Flashen einmal **RESET** drücken.

---

## A) Im Webbrowser (ohne Software-Installation)

Benötigt **Chrome** oder **Edge** auf einem Computer. Firefox, Safari und Handys können das nicht.

### A1) Über die Flash-Webseite (falls GitHub Pages eingerichtet ist)
1. Die Flash-Seite des Projekts öffnen (Adresse siehe unten: *GitHub Pages einrichten*).
2. Board in den **Download-Modus** bringen (siehe oben).
3. Das **Board auswählen** (vorausgewählt ist das Waveshare ESP32-S2-LCD-0.96).
4. **Firmware installieren** klicken, den Anschluss auswählen und **Install** bestätigen.
5. Nach „Installation complete“ einmal **RESET** drücken.

### A2) Über den Espressif Web-Flasher (geht immer, auch bei privatem Repository)
1. Im Repository unter **Releases → latest** die Datei für das verwendete Board herunterladen:
   **`textdisplay.bin`** (Waveshare ESP32-S2-LCD-0.96) oder
   **`textdisplay-t-display-s3.bin`** (LILYGO T-Display-S3).
2. Board in den **Download-Modus** bringen.
3. https://espressif.github.io/esptool-js/ öffnen.
4. Baudrate **460800** lassen und auf **Connect** klicken. Den Anschluss wählen
   (z. B. „ESP32-S2“, „ESP32-S3“, „USB JTAG/serial debug unit“ oder „COMx“).
5. Unter *Flash Address* **`0x0`** eintragen und die heruntergeladene Datei auswählen.
6. **Program** klicken und warten, bis „Leaving…“ erscheint.
7. Einmal **RESET** drücken.

---

## B) Mit der Arduino IDE aus einem ZIP

Der Sketch braucht **keine zusätzlichen Bibliotheken**.

1. Code als ZIP herunterladen, auf einem von zwei Wegen:
   - Unter **Releases → latest** die Datei **`Textdisplay-Arduino.zip`** laden (enthält nur den Sketch), **oder**
   - auf der Repository-Startseite **Code → Download ZIP** wählen.
2. ZIP entpacken. Wichtig ist der Ordner **`Textdisplay`**, der die Datei `Textdisplay.ino` enthält.
   Ordner- und Dateiname müssen gleich bleiben.
3. Arduino IDE (Version 2.x) starten. Falls noch nicht geschehen:
   **Datei → Einstellungen → Zusätzliche Boardverwalter-URLs** →
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json` eintragen,
   dann im **Boardverwalter** nach „esp32“ suchen und **esp32 by Espressif Systems** installieren.
4. **Datei → Öffnen** → `Textdisplay/Textdisplay.ino`.
5. Unter **Werkzeuge** einstellen (Waveshare ESP32-S2-LCD-0.96):
   | Einstellung | Wert |
   |---|---|
   | Board | **ESP32S2 Dev Module** |
   | USB CDC On Boot | **Enabled** |
   | Upload Mode | **Internal USB** (falls vorhanden) |
   | Flash Size | **4MB** |
   | Partition Scheme | **Default 4MB with spiffs** |
   | Port | der Anschluss des Boards |

   Für das **LILYGO T-Display-S3** stattdessen: Board **LilyGo T-Display-S3**,
   *USB CDC On Boot* **Enabled**, sonst die Voreinstellungen lassen. Welcher Display-Treiber
   gebraucht wird, erkennt der Sketch selbst am Chip.
6. Board in den **Download-Modus** bringen, dann **Hochladen** (Pfeil-Symbol).
7. Nach „Hard resetting…“ einmal **RESET** drücken.

Danach kann man im **Seriellen Monitor** (115200 Baud) Text eintippen oder Befehle eingeben, z. B. `/help`.

---

## C) Mit PlatformIO
```
pio run -e esp32s2-lcd -t upload      # Waveshare ESP32-S2-LCD-0.96
pio run -e t-display-s3 -t upload     # LILYGO T-Display-S3
pio device monitor
```
`pio run` allein baut beide. Bei jedem Build entsteht zusätzlich
`.pio/build/<umgebung>/textdisplay.bin`, die komplette Firmware für die Web-Flasher (Adresse `0x0`).

---

## Für Projektbetreuer: automatische Builds

Bei jedem Push auf `main` baut GitHub Actions (`.github/workflows/firmware.yml`) die Firmware
für beide Boards und aktualisiert das Release **latest** mit `textdisplay.bin`,
`textdisplay-t-display-s3.bin` und `Textdisplay-Arduino.zip`.
Manuell starten: **Actions → Firmware → Run workflow**.

### GitHub Pages einrichten (für Weg A1)
GitHub Pages für ein **privates** Repository gibt es nur mit einem kostenpflichtigen
GitHub-Plan. Für ein öffentliches Repository ist es kostenlos.
1. **Settings → Pages → Build and deployment → Source: GitHub Actions**.
2. **Settings → Secrets and variables → Actions → Variables** → neue Variable
   `ENABLE_PAGES` mit dem Wert `true` anlegen.
3. Workflow einmal neu starten. Die Flash-Seite liegt dann unter
   `https://<benutzername>.github.io/<repository>/`.
