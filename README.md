# CampingLogger ESP32

Ein einfacher Logger für Temperatur, Luftfeuchtigkeit und Batteriestatus mit ESP32, Deep Sleep und MOSFET-Schaltung.

## Features

- BME280 Sensor für Temperatur und Luftfeuchtigkeit
- Speicherung der Messwerte auf SD-Karte als CSV-Datei
- Anzeige der Werte auf OLED-Display (72x40)
- Boot-Zähler auf SD-Karte (bootcount.txt) zur Dateinamenverwaltung
- Deep Sleep mit Wakeup über Timer oder Button (GPIO)
- MOSFET-Steuerung zum Abschalten von Sensoren und Display für Stromsparmodus

## Hinweise

- Vor dem ersten Start muss `bootcount.txt` mit dem Inhalt `1` manuell auf die SD-Karte gelegt werden.
- Neue Log-Dateien werden automatisch mit der Bootnummer benannt: `/camping_log_00001.csv`, `/camping_log_00002.csv`, ...
- OLED-Fonts von [u8g2](https://github.com/olikraus/u8g2/wiki/fntlistall) verwendet.

## Pinbelegung (Beispiel)

- CS SD-Karte: GPIO 20
- Gate MOSFET: GPIO 21
- Batterie Messung: ADC A0
- Wakeup Button: D1 (GPIO mit Pullup)
