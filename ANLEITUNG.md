# Anleitung: Text auf dem Display ändern

> Zum Ausdrucken gibt es diese Anleitung auch als **eine DIN-A4-Seite mit Bildern**: [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf)

Das kleine Display zeigt einen Text als Leuchtschrift an. Ist der Text zu lang, läuft er
von rechts nach links durch. Den Text kannst du ganz einfach mit dem Handy ändern. Eine App
brauchst du dafür nicht.

## 1. Display einschalten
Das Display über das USB-C-Kabel mit einem USB-Netzteil, einer Powerbank oder einem Computer
verbinden. Nach ein paar Sekunden erscheint der Text.

## 2. Mit dem Handy verbinden
1. Am Handy die **WLAN-Einstellungen** öffnen.
2. Das WLAN **`Textdisplay`** auswählen.
3. Passwort eingeben: **`textdisplay`**
4. Falls das Handy meldet, dass dieses WLAN „kein Internet“ hat: **trotzdem verbunden bleiben**.

## 3. Einstellungsseite öffnen
Meist öffnet sich die Einstellungsseite nach dem Verbinden von selbst.
Falls nicht: im Browser (Safari, Chrome …) diese Adresse eingeben:

> **http://192.168.4.1**

## 4. Text ändern
1. Ganz oben in das Feld **„Angezeigter Text“** den neuen Text tippen.
2. Auf **Speichern** tippen. Es erscheint „Gespeichert ✓“.

Fertig! Der Text bleibt gespeichert, auch wenn das Display ausgesteckt wird.

Danach kannst du das Handy wieder mit deinem normalen WLAN verbinden.

## Was sonst noch geht
Weiter unten auf der Seite kannst du mit Schiebereglern Folgendes einstellen. Jede Änderung
siehst du sofort auf dem Display. Damit sie bleibt, auf **Speichern** tippen.

- **Farben:** Leuchtfarbe, Farbe der unbeleuchteten Segmente, Hintergrund
- **Schrift:** Größe, Breite, Strichstärke, Schrägstellung
- **Helligkeit**
- **Lauftext:** Geschwindigkeit und Abstand, bevor der Text von vorn beginnt

## Die BOOT-Taste
Neben dem USB-Anschluss sitzen zwei kleine Tasten. Die mit der Aufschrift **BOOT** hat zwei
Funktionen:

| Drücken | Was passiert |
|---|---|
| **einmal** | Die Schrift dreht sich um 180°, falls sie auf dem Kopf steht. |
| **zweimal schnell** | WLAN-Name, Passwort und Adresse laufen über das Display, falls du sie vergessen hast. |

Die Taste **RESET** startet das Display neu. Deine Einstellungen gehen dabei nicht verloren.

## Gut zu wissen
- Die Schrift kennt **nur Großbuchstaben**. Es ist egal, ob du groß oder klein schreibst.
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
| Schrift ist blau statt rot | Das lässt sich nur über die USB-Konsole beheben (Befehl `bgr 0`, siehe [README](README.md)). |
