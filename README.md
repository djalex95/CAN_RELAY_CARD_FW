# CAN Relay 2002 · Rev. 0.21

Lokaler Entwicklungsstand 0.1.6 für die vier Relais des STM32C552CET6 mit 8-MHz-Quarz. App und CAN-Bootloader verwenden dieselbe NMEA2000-STM32-Bibliothek wie der CAN LED-Dimmer. Bluetooth ist nicht enthalten. [Arbeitsstand und Prüfplan](STATUS.md).

## Spulenansteuerung ab 0.1.4

Die reguläre App mit und ohne UART verwendet für K1 bis K4 [app/relay_config.h](app/relay_config.h). Nach Änderungen neu bauen. Jedes Define lässt sich auch über die Compileroption -D setzen.

| Define | Vorgabe | Bedeutung |
|---|---:|---|
| RELAY_PWM_HZ | 20000 | Gemeinsame Frequenz in Hz |
| RELAY_PULL_IN_MS | 200 | Mindestdauer in ms mit 100 % beim Einschalten jedes Kanals |
| RELAY_HOLD_PERCENT | 50 | Tastgrad nach dem Anziehen. Bei 100 bleibt der Ausgang dauerhaft High |

TIM2 läuft mit 144 MHz. Seine Interrupts schalten PB12 bis PB15 über GPIO. Der Treiber reserviert bei PWM mindestens 5 µs je Schaltphase. Der Anzug läuft pro Kanal unabhängig, auch nach EEPROM-Wiederherstellung. Ein erneuter Ein-Befehl verlängert einen laufenden Anzug nicht. Aus schaltet sofort ab. Vor dem Bootloader-Wechsel stoppt die App den Timer und setzt alle vier Ausgänge Low. Die Spulen-PWM bleibt für NMEA2000 und Cerbo unsichtbar. Diese stellen jeden Kanal als Ein/Aus-Schalter dar.

Ab 0.1.5 prüft die Hauptschleife bei aktiver PWM die NVIC-Freigabe und Priorität von TIM2. Bleiben die Update-Interrupts bei 20 kHz für mindestens 3 ms laut Systemtick aus, legt sie die eingeschalteten Kanäle auf volle Ansteuerung und startet den Timer erneut. Sobald die Interrupts wieder laufen, übernimmt die PWM. Bei einem dauerhaften Fehler kann der Strom entsprechend steigen. Ein angehaltener Prozessor kann die GPIO-PWM und ihre Überwachung nicht ausführen. Für Zeitmessungen externe Messgeräte verwenden.

Die Voreinstellung ist ein Entwicklungswert für die Prüfung ohne Last. Die Kurzversuche an K1 ersetzen keine Langzeit- oder Temperaturprüfung. Der separate Prüfbuild relay_coil verwendet weiterhin sein eigenes Zeitlimit.

## LED-Anzeige

| LED | Verhalten in der App |
|---|---|
| HB, PA7 | Ohne bestätigte Kommunikation 100 ms an und 1900 ms aus. Bei funktionierendem Bus 800 ms an und 200 ms aus. |
| ERR, PA6 | Leuchtet bei fehlender NMEA-Bereitschaft, Speicherfehler oder erkanntem Stillstand der PWM. Bei fehlgeschlagenem Start von TIM2 leuchtet ERR dauerhaft und die Ausgänge bleiben aus. |

Für den langen HB-Impuls müssen die NMEA-Adresse beansprucht und eine eigene CAN-Übertragung innerhalb der letzten drei Sekunden bestätigt worden sein. Error-Passive oder Bus-off setzt die Bestätigung zurück. Die Bestätigung belegt keinen bestimmten Empfänger. Ein fehlender CAN-Partner allein muss ERR nicht einschalten. ERR überwacht keine mechanischen Kontakte. Im Bootloader zeigt ERR ein fehlendes gültiges App-Image oder einen Initialisierungsfehler an. Die HB-Doppelblitze des Bootloaders bleiben unverändert.

## Entwicklung in VS Code

Den Ordner **CAN_RELAY/fw** zum Workspace hinzufügen oder separat öffnen. Im gemeinsamen Workspace mit dem Dimmer unter **Terminal → Aufgabe ausführen** gezielt nach **Relais** suchen. Vor dem Flashen den Tasknamen prüfen, da der Dimmer einen eigenen Flash-Task hat. Für die Relaiskarte das CMake-Preset **relay_uart** wählen. Die Aufgaben verwenden es automatisch.

| Aufgabe im Menü Relais | Funktion |
|---|---|
| UART bauen und testen | UART-App bauen, Hosttests und simuliertes CAN-Update ausführen, ohne Gerät |
| SWD bauen + App flashen | Nach erfolgreichem Build mit genau einem ST-LINK und NRST die App schreiben, zurücklesen und neu starten |
| CAN Info | Per PCAN-USB Gerätekennung und Version abfragen |
| CAN Startoption lesen | EEPROM-Startoption über CAN abfragen |
| CAN Schaltstatus anzeigen | PGN 127501 aller Sender mit Adresse, Bank und K1 bis K4 anzeigen. Strg+C beendet die Anzeige |
| CAN bauen + App flashen | Nach erfolgreichem Build die LDIMG mit dem CAN-Bootloader übertragen |

Für die Erstprogrammierung und Bootloader-Recovery weiter das Produktionstool verwenden. Der SWD-Task benötigt STM32CubeProgrammer im Standardpfad und den bereits UID-gebundenen Relais-Bootloader 0.1.0. Er prüft Chip, Speichergröße, Bankzuordnung, Bootloader und UID. Er schreibt ab 0x08010000 einschließlich Manifest, prüft Bootloader und geschriebene Daten durch Rücklesen und fordert einen Reset an. Anschließend den Start per UART mit version und stat prüfen. Die lokale Bildprüfung **python tools/flash_app.py** greift ohne --flash auf kein Gerät zu. Der Debug-Eintrag **Relais | Laufende UART-App debuggen (Attach)** setzt passende lokale ELF-Dateien voraus.

### Erster CAN-Test ohne Last

1. Relaiskarte und PCAN-USB auf einem eigenen, beidseitig terminierten Prüfbus verbinden. Klassisches CAN mit 250 kbit/s. Für die PCAN-Aufgaben den PEAK-Treiber und python-can installieren.
2. **CAN Info** ausführen. Je nach verwendetem Paket App 0.1.6 bzw. 0.1.2, Bootloader 0.1.0 und die tatsächlich beanspruchte Adresse prüfen.
3. **CAN Schaltstatus anzeigen** starten. Per UART **ch 1 on** und **ch 1 off** senden. Bei Standardkonfiguration für Adresse 41 und Bank 1 den Wechsel von K1 verfolgen. Kontakt separat prüfen. Mit K2 bis K4 wiederholen. Die Anzeige liest die ersten vier Kanäle aller Schaltbanken, daher Sender und Bank beachten.
4. Anzeige beenden. **CAN Startoption lesen** mit **stat** vergleichen. Danach PGN 127502 von einem zweiten Teilnehmer testen. Vor dem ersten CAN-Update die eindeutige Gerätezuordnung prüfen und SWD für die Wiederherstellung bereithalten.

## UART-Prüfstand · J9

Für 0.1.6-dev den VS-Code-Task oder die lokal gebaute LDIMG verwenden. Die nachfolgende Stationsanleitung gilt für 0.1.2-dev ohne automatische Halte-PWM.

SW1 bis SW4 sind am Prüfmuster inzwischen bestückt. Die separate Debug-App ermöglicht den Relaistest ohne Taster. Der Bootloader bleibt 0.1.0. In Campertronic Produktion 1.14.0 im Adminmodus unter Entwicklerprogrammierung das Profil 2002 / Rev. 0.21 wählen und Debug aktivieren. Vor dem Programmieren FW 0.1.2 DEBUG und Boot 0.1.0 prüfen. Ohne Debug bleibt das veröffentlichte 0.1.0-Paket ohne Schaltkonsole ausgewählt.

J9 mit einem 3,3-V-UART verbinden. Pin 1 an GND, Pin 2 (PA2 TX) an RX des Adapters, Pin 3 (PA3 RX) an TX. Keine Versorgung anschließen. SWD an J6 allein stellt keine UART-Verbindung her. Terminal auf 115200 Baud, 8N1, keine Flusssteuerung einstellen. Im ANSI-Terminal lokales Echo und lokale Zeilenbearbeitung ausschalten. Die Karte zeigt die Eingabe am Prompt relay> an. Jeder Befehl endet mit CR, LF oder CRLF. Nur einen Befehl senden und die Antwort abwarten.

| Befehl | Wirkung |
|---|---|
| stat | Sollwerte K1 bis K4, Startoption, Speicherfehler, NMEA-Zustand und Adresse anzeigen |
| on 1 | K1 einschalten |
| off 1 | K1 ausschalten |
| toggle 1 | K1 umschalten |
| off all | Alle Kanäle ausschalten |
| ch 2 toggle | K2 umschalten. Auch on und off möglich |
| start | Startoption anzeigen |
| start last | Aktuelle Sollwerte speichern und beim Start wiederherstellen |
| start off | Beim nächsten Start ausgeschaltet bleiben. Laufende Ausgänge bleiben unverändert |
| can | NMEA-Zustand, Adresse, Bank und Fehlerzähler anzeigen |
| version | Firmware, Revision und Seriennummer anzeigen |
| history | Letzte acht Eingaben auflisten |
| clear | Terminal leeren |
| help | Befehle anzeigen |

Bis zu 63 ASCII-Zeichen, Befehle unabhängig von Groß- und Kleinschreibung. Wörter mit je einem Leerzeichen trennen. ↑ und ↓ blättern im Verlauf, ↓ am Ende holt den Entwurf zurück. ← und → bewegen den Cursor. Pos1 und Ende oder Strg+A und Strg+E springen zum Anfang und Ende. Backspace und Entf löschen Zeichen. Tab ergänzt eindeutige kleingeschriebene Befehlsnamen am Zeilenende. Strg+U leert die Zeile, Strg+C bricht ab. Erst Enter führt den Befehl aus.

Am Prüfstand zuerst version, stat und can lesen. N2K=2 bedeutet, dass die lokale Adressbeanspruchung abgeschlossen ist. Den tatsächlichen Empfang auf einem zweiten CAN-Teilnehmer prüfen. Für den Speichertest ohne Last start last senden, ch 1 on ausführen und mindestens drei Sekunden warten. Nach dem Neustart K1 und stat prüfen. Mit off all und start off zurücksetzen und nach einem weiteren Neustart kontrollieren.

Kanalnummern 1 bis 4. Ohne Last erst stat, dann pro Kanal on und off testen. LED und Kontakt separat prüfen. Die Anzeige liefert keine mechanische Rückmeldung. Bei Startoption last werden auch UART-Schaltungen nach zwei Sekunden Ruhe gespeichert. Zum Abschluss off all senden, drei Sekunden warten und stat prüfen. Die Konsole benötigt keine Anmeldung und ist nur für den lokalen Prüfstand vorgesehen.

Der Build mit **./tools/build.ps1 -Uart** legt die Testdateien getrennt in build/v0.1.6-dev ab. Beim normalen Build ist RELAY_UART ausgeschaltet. Die Produktion nutzt eine fest geprüfte BIN mit UID-Bindung. Für ein bestehendes Gerät mit Bootloader ist auch die separate LDIMG per CAN nutzbar.

## Erstprogrammierung

1. Die Karte ohne angeschlossene Lasten testen. Den Aufdruck **2002 / 0.21** prüfen. ST-LINK mit NRST an J6 anschließen. BTN4 loslassen.
2. Das lokale ZIP **Campertronic Produktion 1.7.0** vollständig entpacken. In der Station **CAN-Relaiskarte · 0.21** wählen und **Programmieren** starten. Beim leeren Chip die Revision vom Aufdruck eingeben.
3. Rücklesen und Startprüfung abwarten. Die grüne Heartbeat-LED wechselt alle 500 ms. Zuerst Taster und Kanal-LEDs prüfen.

Die BIN im Release ist eine **ungebundene Stationsvorlage**. Nur die Station ergänzt die UID und Prüfsumme des Bootloaders. Direktes Schreiben der BIN mit CubeProgrammer führt zu einem Startstopp. Die Station enthält bereits die passende BIN. Das Stationspaket wird separat lokal bereitgestellt. Die LDIMG enthält nur die App und ist für CAN-Updates bestimmt.

## Cerbo GX

Auf dem Testplatz läuft Venus OS v3.85 mit dem lokalen Treiberskript dbus-n2k-dimmer 1.15-dev. Es erkennt CAN Relay über Hersteller 2042, Produkt 2002 und Modellbezeichnung. Beim Dimmer bleibt die bisherige Erkennung erhalten. Der Treiber bietet die Relais als Ein/Aus-Schalter an. Settings/CustomName speichert den Kanalnamen am GX. Settings/StartupState gilt für die gesamte Karte, 0 bedeutet Aus und -1 letzter Wert. Die Karte speichert diese Startoption über CAN im EEPROM.

Das Paket v1.14 erfordert noch vier manuelle --relay-channel-Einträge unter EXTRA in /data/setupOptions/dbus-n2k-dimmer/config. Pro Kanal den 16-stelligen hexadezimalen NMEA-NAME des Gerätes und die Nummer 0 bis 3 mit Doppelpunkt verbinden. Der Entwicklungsstand ist lokal installiert, ein Paketupdate kann ihn überschreiben. Vor Änderungen die Konfiguration sichern. Nach einem Neustart von dbus-n2k-dimmer die Kanalerkennung abwarten. Unter SwitchableOutput müssen Settings/Type den Wert 1 und Settings/ValidTypes den Wert 2 haben.

## Spulenversuch K1 · separater Build

Nur am lastfreien Prüfstand, mit Startoption off und allen Kanälen aus. Der normale Build enthält die Versuchsfunktion nicht. Den separaten Build in einer Umgebung mit der ARM-Toolchain erstellen.

~~~powershell
cmake --preset relay_coil
cmake --build --preset relay_coil
python tools/package.py --coil
~~~

Die LDIMG unter build/v0.1.3-bench ist nur für diese Versuche vorgesehen. Bei diesem Build ist das Aktivieren von start last gesperrt. Vorher mit der normalen App off all und start off ausführen. Die UART-Befehle **coil 100**, **coil 90**, **coil 80**, **coil 75**, **coil 70**, **coil 65**, **coil 60**, **coil 55**, **coil 50**, **coil 45**, **coil 40** und **coil 35** starten je einen Versuch mit K1. **coil** zeigt die Zähler, **off all** beendet den Versuch. Alternativ kann ein Debugger im laufenden Programm das RAM-Symbol coil_bench_request mit 0x4B315000 plus Prozentwert beschreiben. Die Adresse ausschließlich aus dem passenden ELF bestimmen. Während der Messung keine weiteren Schaltbefehle senden.

Der Ausgang zieht 200 ms voll an. Der Timer erzeugt anschließend über GPIO-Interrupts für 5 s eine Halteansteuerung mit nominell 20 kHz. Bei 100 Prozent bleibt der Ausgang durchgehend High. Die abgetasteten GPIO-Pegel und die Sollwerte über CAN geben keine Auskunft über Kontaktkraft und Spulentemperatur. Nach Abschluss wieder die normale UART-App verwenden. Ergebnisse im [Prüfprotokoll](STATUS.md).

## CAN und Startverhalten

Klassisches CAN mit 29-Bit-IDs und 250 kbit/s. Testadresse 41, Schaltbank 1, vier binäre Kanäle. Die Adresse kann sich bei einem Konflikt ändern. PGN 127502 schaltet, 127501 meldet den Sollzustand der Relais und 127500 die einzelnen Kanäle. Es gibt keine Rückmeldung der mechanischen Kontakte. Auf einem isolierten Prüfbus mit eindeutig zugeordneter Bank testen. Weitere Geräte mit derselben Bank können auf denselben Befehl reagieren.

Für Windows mit PCAN-USB, installiertem PEAK-Treiber und Python im Ordner der Release-Dateien ausführen.

~~~powershell
python -m pip install python-can
python can_update.py info
python can_update.py startup get
python can_update.py startup last
python can_update.py startup off
~~~

Die letzten beiden Befehle sind Alternativen. Standard ist **off**. **last** speichert alle vier Zustände gemeinsam nach zwei Sekunden ohne weitere Änderung. Vor dem Abschalten mindestens drei Sekunden warten. Ein früherer Stromausfall kann den vorherigen gespeicherten Stand zurückbringen. Bei **off** starten die Relais aus. Das Ändern der Option schaltet keine Ausgänge. Bei mehreren Geräten die Adresse vor dem Unterbefehl angeben, beispielsweise mit **--address 41**. Auf Linux mit SocketCAN die Optionen **--interface socketcan-raw --channel can0** verwenden.

## CAN-Update

[Lokaler Testkandidat 0.1.6 ohne UART](docs/CAN_UPDATE_0.1.6.md). Im gemeinsamen Prüfaufbau hat die Relaiskarte Adresse 41 und der Dimmer Adresse 40. Vor dem Flashen die aktuelle Zuordnung überprüfen.

~~~powershell
python can_update.py --address 41 info
python can_update.py --address 41 flash CAN_Relay_2002_rev021_v0.1.6.ldimg
python can_update.py --address 41 info
~~~

Beim Update fallen alle Relais ab. Nach dem Neustart gilt wieder die gespeicherte Startoption. Vor dem Test gegebenenfalls **startup off** setzen. Das Werkzeug prüft Hardwarekennung, Produkt, Länge und CRC. Es sendet ENTER, BEGIN, Datenblöcke bis 128 Byte, FINISH und BOOT. Die Abschlussprüfung liest die laufende App-Version. Die CRC erkennt Übertragungsfehler. Es gibt keine kryptografische Authentifizierung. Nur auf einem vertrauenswürdigen Prüfbus aktualisieren.

### Bootloader über SW4 erzwingen

1. **SW4 (BTN4, PB10) vor dem Einschalten oder Reset gedrückt halten.** Der Bootloader prüft den Eingang vor dem App-Start achtmal auf Low. Die Relais bleiben im Bootloader aus.
2. Beim Doppelblinken der HB-LED loslassen. Ein langer Tastendruck im normalen Betrieb löst keine Recovery aus.
3. Am gemeinsamen Prüfbus das Ziel über die aktuelle Adresse auswählen und die Identität kontrollieren. Für die Relaiskarte auf Adresse 41 zum Beispiel `python bootloader/tools/can_update.py --address 41 info` verwenden. Der Dimmer nutzt dasselbe Protokoll und hat am Prüfstand Adresse 40.

Ohne gültige App wartet der Bootloader auf ein neues Image. Bei gültiger App startet er nach 30 Sekunden ohne Updatekommando. Während der Übertragung blinkt die LED schnell. Nach einem Abbruch das komplette Image erneut übertragen. Der Bootloader selbst wird nur über SWD ersetzt.

## Bauen und prüfen

~~~powershell
# Im lokalen Checkout des Entwicklungsbranches feature/relay-hold-pwm
git submodule update --init
./tools/build.ps1
~~~

Getestet mit CMake 4.3, Ninja, Visual Studio Build Tools 2026, Python 3.14 und GNU Tools for STM32 15.3.1+st.1 unter Windows. Cube-Packs unter %LOCALAPPDATA%/stm32cube/packs mit CMSIS 6.4.0, STM32C5 DFP und HAL 2.2.0 sowie syscalls 2.0.2. Der Build prüft den Bibliotheks-Commit, baut beide Images, führt die Hosttests aus und überträgt das erzeugte Image im Simulator. Die lokalen Ausgaben liegen in build/v0.1.6. Für den veröffentlichten Stand vor dem Build den Tag v0.1.0 wählen. Die ELF-Dateien sind für lokales Debugging.

## CubeMX2 neu generieren

Im Firmwareordner mit installierter Cube-CLI und gespeichertem can_relay_card.ioc2 ausführen.

~~~powershell
python tools/cube_generate.py
~~~

Das Skript exportiert zweimal in getrennte temporäre Verzeichnisse unter build. Es vergleicht die Exportdateien byteweise, ausgenommen die vom Generator veränderte IOC-Kopie und die Exporthistorie. Es prüft die Pinbelegung, Startpegel, HSE und CAN-Timing. Anschließend vergleicht es die C- und Headerdateien aus generated/hal mit dem Arbeitsstand. Unterschiedliche Zeilenenden sind zulässig.

Nach einer beabsichtigten Änderung die gemeldeten HAL-Dateien prüfen und übernehmen.

~~~powershell
python tools/cube_generate.py --apply
git diff -- generated/hal
./tools/build.ps1
~~~

Vor dem Übernehmen eigene Änderungen an generierten Dateien sichern. Bei geänderter Dateiliste ist eine manuelle Prüfung der Build-Integration nötig. Kein direkter Export mit --force in das Repository. Das Skript schützt main.c, CMake, Bootloader und das Linkerskript mit App-Start 0x08012000 und 16 KiB Stack, indem es nur HAL-Quellen übernimmt.

Die Produktionsstation 1.7.0 enthält das veröffentlichte Image von v0.1.0. Der neue GPIO-Export erzeugt eine andere App-Prüfsumme. Für einen künftigen Release müssen Versionskennung, Paket und Prüfsummen gemeinsam aktualisiert werden.
