# Wortuhr für ESP32

Modulare Firmware für eine Wortuhr mit 11 x 10 Buchstaben, vier Minutenpunkten, WS2812-kompatiblen LEDs, DS3231, NTP und vollständiger Browsersteuerung.

## Funktionen

- Deutsche Zeitanzeige in Fünf-Minuten-Schritten mit vier Minutenpunkten
- Umschaltbare Viertel-Dialekte
- Einstellbare Farben, Helligkeit, Nachtmodus und Strombegrenzung
- Weiche Übergänge ohne blockierende Wartezeiten
- DS3231 als lokale Zeitquelle, NTP-Synchronisierung und Sommerzeit
- WLAN-Client mit automatischem Einrichtungsnetz
- Browseroberfläche mit Live-Matrix, Timer und Systemstatus
- Piktogramme für Herz, Läufer, Smiley, Sonne, Mond, Sanduhr und Glocke
- Editor für eigene Animationen mit bis zu acht Einzelbildern
- Konfigurationsimport und Konfigurationsexport
- Firmwareupdate über den Browser

## Hardware

- ESP32 DevKit
- 114 adressierbare LEDs, 110 für die Matrix und 4 Minutenpunkte
- DS3231 RTC-Modul
- Externes 5-V-Netzteil passend zur maximalen LED-Leistung
- Gemeinsame Masse für ESP32, LEDs und Netzteil
- Empfohlen: 330-Ohm-Widerstand in der Datenleitung
- Empfohlen: großer Elektrolytkondensator zwischen 5 V und Masse am LED-Eingang

Standardbelegung:

| Funktion | ESP32-Pin |
| --- | --- |
| LED-Daten | GPIO 5 |
| DS3231 SDA | GPIO 21 |
| DS3231 SCL | GPIO 22 |

Die LED-Matrix ist zeilenweise im Schlangenmuster verdrahtet. Die vier Minutenpunkte folgen auf die 110 Matrix-LEDs. Eine abweichende Verdrahtung kann in `src/display/Layout.cpp` angepasst werden.

## Installation

Benötigt wird PlatformIO. Im Projektverzeichnis:

```powershell
pio run
pio run -t upload
pio run -t uploadfs
```

Firmware und LittleFS-Dateisystem müssen beide übertragen werden. Das Zielboard ist standardmäßig `esp32dev`.

## Erststart

1. Nach dem Start versucht die Uhr, das gespeicherte WLAN zu verbinden.
2. Ohne gültige WLAN-Daten öffnet sie nach spätestens 15 Sekunden das Netz `WORTUHR-SETUP`.
3. Standardkennwort: `wortuhr-setup`
4. Im Einrichtungsnetz `http://192.168.4.1` öffnen.
5. Nach erfolgreicher Einrichtung ist die Uhr über `http://wortuhr.local` oder ihre lokale IP-Adresse erreichbar.

Geänderte WLAN-Daten und der Hostname werden nach einem Neustart aktiv. Kennwörter werden nicht an die Browseroberfläche zurückgesendet.

## Tests

```powershell
pio test -e native
```

Die Tests prüfen alle 2.880 Kombinationen aus Stunde, Minute und Dialekt sowie Matrixzuordnung und Sonderfälle.

## Browserfunktionen

- Dashboard mit aktueller Uhrzeit, Verbindung, Temperatur und Live-Matrix
- Sofortige Vorschau für Farbe, Helligkeit und Effekte
- Timer mit Glockenanimation
- Auswahl und Wiedergabe eingebauter Piktogramme
- Eigener Pixel-Editor für mehrteilige Animationen
- WLAN-, NTP-, Zeitzonen- und RTC-Konfiguration
- JSON-Import und JSON-Export der Konfiguration
- OTA-Update einer zuvor mit PlatformIO erzeugten Firmwaredatei

## Projektstruktur

| Pfad | Inhalt |
| --- | --- |
| `src/core` | Reine Logik zur Bildung der Zeitphrase |
| `src/display` | Matrixlayout, Framebuffer und LED-Ausgabe |
| `src/effects` | Piktogramme, Animationen und Timer |
| `src/time` | RTC, NTP und Zeitzone |
| `src/network` | WLAN, Einrichtungsnetz, DNS und mDNS |
| `src/web` | REST-API, statische Dateien und OTA |
| `data` | Browseroberfläche für LittleFS |
| `test` | Native Unity-Tests |

Die ursprüngliche Datei `Wortuhr Code V3.txt` bleibt unverändert als Referenz erhalten.

## Hinweise zur Stromversorgung

Die LEDs dürfen nicht über den 5-V-Pin des ESP32 versorgt werden. Die konfigurierte Strombegrenzung reduziert das Risiko, ersetzt aber keine passend dimensionierte Stromversorgung, Verkabelung und Absicherung.
