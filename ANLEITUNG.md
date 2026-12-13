# Anleitung: Text auf dem Display ändern

> Zum Ausdrucken gibt es diese Anleitung auch als **DIN-A4-Blatt mit Bildern** (Vorder- und Rückseite, beidseitig drucken): [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf)

Das kleine Display zeigt einen Text als Leuchtschrift an. Ist der Text zu lang, läuft er
Zeichen für Zeichen von rechts nach links durch. Der Text lässt sich ganz einfach mit dem Handy ändern. Eine App
ist dafür nicht nötig.

## 1. Display einschalten
Das Display über das USB-C-Kabel mit einem USB-Netzteil, einer Powerbank oder einem Computer
verbinden. Nach ein paar Sekunden erscheint der gespeicherte Text. Ist noch kein Text
gespeichert, zeigt das Display den WLAN-Namen und die Adresse der Einstellungsseite an.

## 2. Mit dem Handy verbinden
1. Am Handy die **WLAN-Einstellungen** öffnen.
2. Das WLAN **`Textdisplay`** auswählen. In der Standardeinstellung ist **kein Passwort** nötig.
   Falls doch eines festgelegt wurde, siehe „WLAN-Passwort (optional)“ weiter unten.
3. Falls das Handy meldet, dass dieses WLAN „kein Internet“ hat: **trotzdem verbunden bleiben**.

## 3. Einstellungsseite öffnen
Meist öffnet sich die Einstellungsseite nach dem Verbinden von selbst.
Falls nicht: im Browser (Safari, Chrome …) diese Adresse eingeben:

> **http://192.168.4.1**

## 4. Text ändern
Ganz oben in das Feld **„Angezeigter Text“** den neuen Text tippen. Das Display zeigt ihn sofort,
kurz danach wird er automatisch gespeichert (unten erscheint „Gespeichert ✓“).

Fertig! Der Text bleibt gespeichert, auch wenn das Display ausgesteckt wird.

Danach kann das Handy wieder mit dem gewohnten WLAN verbunden werden.

## Uhrzeit anzeigen (statt Text)
1. Auf der Einstellungsseite im Abschnitt **Uhrzeit** den Haken bei
   **„Uhrzeit statt Text anzeigen“** setzen.
2. Das Display zeigt jetzt Stunden und Minuten mittig (z. B. 08:05), der Doppelpunkt blinkt im Sekundentakt. Ist **2 Zeilen**
   eingestellt, steht darunter das Datum (Tag.Monat.), ebenfalls mittig. Mit
   6 oder mehr Zeichen je Zeile kommen Sekunden und Jahr dazu (z. B. 08:05:30 und 13.12.26, bei 8
   Zeichen 13.12.2026, nur T-Display-S3). Auf Englisch zeigt die Uhr 12 Stunden und das Datum als
   Monat/Tag/Jahr (z. B. 08:05 und 12/13/26), ab 8 Zeichen mit AM/PM. Die Uhr nutzt dann
   beide Zeilen, die Texte der Zeilen 1 und 2 bleiben gespeichert.
   Solange die Uhrzeit noch nicht gestellt ist, steht dort `--:--`.

**Woher kommt die Uhrzeit?**
- **Ohne Internet:** Beim Öffnen der Einstellungsseite übernimmt das Display die Uhrzeit
  automatisch vom Handy. Mit **„Uhrzeit vom Handy übernehmen“** geht das jederzeit noch einmal.
  Danach läuft die Uhr im Display selbst weiter. Nach dem Ausstecken ist sie wieder weg und muss
  neu übernommen werden (einfach die Einstellungsseite öffnen).
- **Mit Internet:** Ist im Abschnitt **WLAN** ein vorhandenes WLAN (z. B. zu Hause) eingetragen, holt sich das Display die
  Uhrzeit selbst aus dem Internet, auch nach dem Ausstecken.

Die Uhr zeigt deutsche Zeit und stellt Sommer- und Winterzeit selbst um. Zurück zum Text:
Haken entfernen oder einfach einen neuen Text eintippen.

## Was sonst noch geht
Weiter unten auf der Seite lässt sich Folgendes einstellen. Jede Änderung
ist sofort auf dem Display zu sehen, gespeichert wird automatisch.

- **Farben:** Leuchtfarbe und Hintergrund
- **Unbeleuchtete Segmente:** Sie haben immer die Leuchtfarbe, nur sehr dunkel. Einstellbar ist
  ihre Helligkeit (0 = ganz ausblenden).
- **Zeilen:** eine oder zwei Zeilen, beide gleich groß. Bei zwei Zeilen hat jede Zeile ein eigenes
  Textfeld (**Zeile 1**, **Zeile 2**); eine zu lange Zeile läuft für sich als Lauftext durch.
- **Zeichen je Zeile (Schriftgröße):** 3 bis 6 Zeichen, beim LILYGO T-Display-S3 bis 8 (ab 6 zeigt die Uhr Sekunden und Jahr)
- **Schriftform:** Breite, Strichstärke, Schrägstellung
- **Helligkeit**
- **Lauftext:** Geschwindigkeit, Anzahl der Leerstellen, bevor der Text von vorn beginnt, und
  Überblendung zwischen den Schritten (0 = aus)

Mit **Standardeinstellungen wiederherstellen** (ganz unten) werden alle diese
Einstellungen auf den Auslieferungszustand zurückgesetzt. Text und WLAN bleiben dabei erhalten.

## WLAN-Passwort (optional)
**Standardeinstellung: Das WLAN `Textdisplay` hat kein Passwort.** Das ist am einfachsten.
Allerdings kann sich dann jeder in der Nähe verbinden und den Text ändern.

**Passwort festlegen:**
1. Einstellungsseite öffnen (Schritte 2 und 3).
2. Ganz nach unten zum Abschnitt **WLAN** scrollen.
3. Den Haken bei **„Hotspot ohne Passwort (offen)“** entfernen.
4. Ein Passwort mit **mindestens 8 Zeichen** eingeben.
5. Auf **„WLAN speichern & neu starten“** tippen. Das Display startet neu.
6. Am Handy erneut mit `Textdisplay` verbinden, jetzt mit dem neuen Passwort.

**Zurück zur Standardeinstellung (ohne Passwort):** Im Abschnitt **WLAN** den Haken bei
**„Hotspot ohne Passwort (offen)“** setzen und **„WLAN speichern & neu starten“** tippen.

**Passwort vergessen?** Zwei Möglichkeiten:
- BOOT-Taste **zweimal schnell** drücken: Das Display zeigt WLAN-Name, Passwort und Adresse an.
- BOOT-Taste **5 Sekunden gedrückt halten**: Das Passwort wird gelöscht, das WLAN ist wieder offen.

## Die BOOT-Taste
Neben dem USB-Anschluss sitzen zwei kleine Tasten. Die mit der Aufschrift **BOOT** hat drei
Funktionen:

| Drücken | Was passiert |
|---|---|
| **einmal** | Die Schrift dreht sich um 180°, falls sie auf dem Kopf steht. |
| **zweimal schnell** | WLAN-Name und Adresse (und ggf. das Passwort) laufen über das Display. |
| **5 Sekunden halten** | Das WLAN-Passwort wird gelöscht, das WLAN `Textdisplay` ist wieder ohne Passwort. In den letzten 3 Sekunden zählt das Display 3 – 2 – 1 herunter. Wer vorher loslässt, bricht ab. Text und andere Einstellungen bleiben erhalten. |

Die Taste **RESET** (beim LILYGO T-Display-S3: **RST**) startet das Display neu. Die Einstellungen gehen dabei nicht verloren.

## Gut zu wissen
- Die Schrift kennt **nur Großbuchstaben**. Ob groß oder klein geschrieben wird, ist egal: Der Text
  wird automatisch in Großbuchstaben gespeichert.
- **Umlaute** werden ausgeschrieben: aus „Grüße“ wird GRUESSE, aus „ß“ wird SS.
- Bei Buchstaben mit **Akzent** fällt der Akzent weg: aus „Café“ wird CAFE.
- **Emojis** und einige Sonderzeichen (`:` `;` `@` `~`) kann das Display nicht anzeigen.
  Sie werden einfach weggelassen.
- Ein Text darf bis zu 200 Zeichen lang sein.

## Probleme?
| Problem | Lösung |
|---|---|
| WLAN `Textdisplay` taucht nicht auf | Display aus- und wieder einstecken, 10 Sekunden warten. |
| Seite lädt nicht | Prüfen, ob das Handy noch mit `Textdisplay` verbunden ist. Mobile Daten kurz ausschalten. |
| Schrift steht auf dem Kopf | BOOT-Taste einmal drücken. |
| Uhr zeigt `--:--` oder falsche Zeit | Einstellungsseite öffnen und **„Uhrzeit vom Handy übernehmen“** tippen. |
