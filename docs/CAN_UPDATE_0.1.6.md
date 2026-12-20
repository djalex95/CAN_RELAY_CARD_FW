# CAN Relay 2002 · Rev. 0.21 · 0.1.6

Release für den lastfreien Prüfstand. Die Standard-App hat keine UART-Shell. Die Dateien mit -dev sind die UART-Variante. Das Paket aktualisiert nur die App und benötigt den Relais-Bootloader ab 0.1.0. Die BIN-Dateien enthalten Bootloader 0.1.1 und sind nur Vorlagen für die UID-Bindung im lokalen Produktionstool. Keine ungebundene BIN direkt flashen. Keine Freigabe für Lastbetrieb.

## Änderungen gegenüber 0.1.0

- K1 bis K4 ziehen unabhängig 200 ms mit voller Spannung an. Danach hält die App die Spulen mit 50 % bei 20 kHz. Bei ausbleibenden Timerinterrupts kann die Stromaufnahme steigen. ERR zeigt den Stillstand an.
- HB leuchtet bei bestätigter CAN-Übertragung lange und blitzt ohne Bestätigung kurz. Bei CAN-Ausfall behalten die Relais ihren Zustand.
- Automatische NMEA2000-Meldungen verwenden bei blockiertem Sender den aktuellen Zustand. Der gemeinsame Cerbo-Treiber 1.15-dev erkennt die Karte als vier Ein/Aus-Schalter.
- Die Startoption gilt gemeinsam für alle Kanäle. Bei last speichert die Karte den letzten Zustand nach zwei Sekunden ohne weitere Änderung.

## CAN-Update auf dem Prüfstand

Nur für die Relaiskarte 2002 Rev. 0.21. PCAN-USB, 250 kbit/s. Versorgung stabil halten. Vor dem Update Lasten abklemmen. Die Relais fallen beim Neustart ab und können je nach Startoption wieder anziehen. Das Gerät anhand seiner aktuellen Adresse und Kennung prüfen. 41 ist die Adresse der Relaiskarte am Testplatz, 40 gehört hier zum Dimmer. Bei abweichender Adresse alle Befehle entsprechend anpassen.

```powershell
python -m pip install python-can
python can_update.py --address 41 info
python can_update.py --address 41 startup get
python can_update.py --address 41 flash CAN_Relay_2002_rev021_v0.1.6.ldimg
python can_update.py --address 41 info
```

Nach dem Neustart App 0.1.6 und gültiges Image prüfen. Die Versionsnummer im Updateprotokoll ist auch bei 0.1.6-dev identisch. Über PGN 126996 prüfen, dass die Softwarekennung genau 0.1.6 lautet. SHA256SUMS.txt enthält die Prüfsummen von Image, Client und Anleitung.

## Wiederherstellung

SW4 schon vor dem Einschalten oder Reset gedrückt halten. Beim Doppelblinken von HB loslassen und das vollständige Image erneut übertragen. Bei gültiger App startet diese nach rund 30 Sekunden ohne Updatekommando. Bei ungültiger App wartet die Karte auf ein Update. Die Abfrage der Startoption ist nur in der App möglich.

## Prüfgrenzen

Am Muster wurde die UART-Variante 0.1.6-dev mit installiertem Bootloader 0.1.0 erprobt. Der geprüfte Kandidat ohne UART erhielt für den Release eine korrigierte Bootloader-Versionsabfrage. Beide finalen Varianten wurden im CAN-Simulator geprüft. Der Bootloader 0.1.1 wurde auf dem Host getestet, die Prüfung auf der Platine steht aus. Temperatur- und Lastbereich, Kontaktunterbrechungen und PWM-Zeiten unter Buslast sind noch nicht vollständig vermessen.
