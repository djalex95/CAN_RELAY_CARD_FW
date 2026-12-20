# CAN-Relaiskarte 2002 · Rev. 0.21 · STM32C552CET6

## Release 0.1.6 · 20.12.2026

- [GitHub v0.1.6](https://github.com/djalex95/CAN_RELAY_CARD_FW/releases/tag/v0.1.6) für den lastfreien Prüfstand. Standard ohne UART und -dev mit Shell. SWD-Vorlagen mit Bootloader 0.1.1 nur über die lokale Station 1.15.0 mit UID-Bindung programmieren. Die App meldet die installierte Bootloader-Version aus dem Kennungsblock. Beide LDIMG verlangen mindestens 0.1.0 und lassen den Bootloader unverändert.
- Abweichung vom früheren gleichnamigen lokalen Kandidaten durch die geänderte Versionsabfrage. Finales Standardimage 24392 Byte Nutzdaten, LDIMG-SHA256 2b5ea2662981fef94b41d2297b99d0d2a62cc7aa353a694e35f6b3639ab80780. UART 27256 Byte, LDIMG-SHA256 c662a11185cda6e505c1f3dd9b6dfc4b758b65aab2acda9b4a75d6fbe1b3b3cb. Für weitere Tests die Release-Dateien verwenden.
- Gemeinsamer Bibliotheksstand f7cd7b1 veröffentlicht. Je 14 Hosttests mit und ohne UART sowie beide CAN-Simulationen bestanden. Bootloader 0.1.1 beim Hosttest mit UID, CRC, Altmanifest, Abbruch und Wiederanlauf geprüft. SWD-Prüfung von 0.1.1 am Zielgerät und Abnahme unter Last stehen aus. Keine Serienfreigabe.
- [Dimmer 0.2.7 für Rev. 0.5](https://github.com/djalex95/LED_DIMMER_FW/releases/tag/v0.2.7) und [GX-Treiber 1.15](https://github.com/djalex95/dbus-n2k-dimmer/releases/tag/v1.15).

## Vorheriger Entwicklungsstand 0.1.6 · feature/relay-hold-pwm

### Tastentest und lokaler CAN-Kandidat 0.1.6 · 20.12.2026

- [x] SW1 bis SW4 nacheinander am lastfreien Muster mit App 0.1.6-dev betätigt. PGN 127501 auf Adresse 41, Bank 1 zeigte exakt acht Zustandswechsel in der Reihenfolge 01, 00, 04, 00, 10, 00, 40, 00 hex. Zwischen Ein und Aus lagen 1,18 / 2,79 / 3,52 / 3,92 s. Diese Zeiten sind keine Messung der Druckdauer. Keine zusätzlichen Wechsel beobachtet. Nutzer bestätigt die Funktion. Der Dimmer blieb aus. Am Ende alle acht Kanäle per CAN und Cerbo aus. Kontaktverlauf nicht elektrisch erfasst.
- [x] Regressionstest für alle vier Tasten mit 30 ms Entprellung, Halten, kurzem Loslassprellen, zweitem Tastendruck und PGN 127501. Mit und ohne UART jeweils 14 Hosttests und simuliertes CAN-Update erfolgreich.
- [x] Lokales CAN-Paket unter build/candidates/CAN_Relay_2002_rev021_v0.1.6_CAN.zip mit [Anleitung](docs/CAN_UPDATE_0.1.6.md), LDIMG ohne UART, Updateclient und SHA256SUMS.txt. Entpackt, Prüfsummen verglichen und mit dem enthaltenen Client auf Adresse 41 im Simulator erfolgreich geflasht.
- [x] Kandidat 0.1.6 ohne UART aus dem ZIP per PCAN auf 843A6195 installiert. Übertragung 24376 Byte in 5,0 s. PGN 126996 und GX bestätigten 0.1.6, Bootloader 0.1.0 unverändert, gültiges Image, kein ECC-Fehler, Startoption off. Zweiter Tastentest mit 0.1.6 ergab dieselbe Folge aus acht Wechseln ohne Fehlschaltung. Funktion durch Nutzer bestätigt. Dimmer unverändert, alle Ausgänge aus. Diese App bleibt auf dem Muster.
- [x] Finale ZIP nach Ergänzung der Anleitung nochmals entpackt und simuliert. Image und Updateclient bytegleich mit dem beim Hardwaretest verwendeten Paket. SHA256 des ZIP f8d9a6020f2414abb39024ad78b2a7f1f38740d0198935d7482185e599e718d1, der LDIMG 741d1d161092f4ebaba34c721ee180f0cab2e01cb5891a3eab36d51b5a1ff6c2.
- [x] Inzwischen erledigt. NMEA2000-STM32 f7cd7b1 auf dem zugehörigen Remote bereitgestellt. GitHub CI lädt diesen Commit direkt. Für das SWD-Paket wurde die geänderte Bibliothek im Bootloader durch die Versionsanhebung auf 0.1.1 berücksichtigt. Der CAN-Kandidat ersetzt keinen Bootloader. Keine Freigabe für Lastbetrieb.

### Cerbo-Trennung und 20 Schaltzyklen · 20.12.2026

- Nur den Cerbo vom CAN getrennt. PCAN und beide Karten blieben am Bus. Dieser Aufbau prüft den Verlust des Cerbo, keinen vollständigen Ausfall der gegenseitigen CAN-Bestätigung. Ein separater SWD-Leseversuch vor dem Test lief in ein Timeout.
- Dimmer CH1 mit Test-LED bei 27 % und Relais K1 ein. Bei abgezogenem Cerbo nur Adressen 40 und 41 sichtbar. Zwölf Abfragen beider Banken bestätigten unverändert je Kanal 1 ein. Dimmer UART 125 mA, TEC/REC 0, kein Bus-off. Anwender meldete beim Trennen und Wiederverbinden keine Auffälligkeiten. Nach Wiederanschluss zeigte D-Bus beide Zustände korrekt. Über CAN ausgeschaltet, Dimmer neu gestartet und Ausgangssperre bestätigt.
- Relais K1 bis K4 gemeinsam 20 Zyklen lastfrei, 1 s ein und 1 s aus, 40,02 s Gesamtdauer. Zweimal pro Phase PGN 127501 auf beiden Banken abgefragt. 80 von 80 Zustandspaaren korrekt, Bank 1 im Wechsel 0x55 und 0x00, Bank 0 blieb 0x00. Keine Auffälligkeiten laut Anwender. Keine elektrische Kontaktmessung. Alle acht Ausgänge anschließend auch laut Cerbo aus.
- Beim ersten Abmelden der Geräte startete der gemeinsame Cerbo-Treiber automatisch neu. Fehler in der Behandlung privater D-Bus-Verbindungen isoliert nachgestellt. Details im STATUS.md von dbus-n2k-dimmer.
- Nach Treiberkorrektur bei ausgeschalteten Ausgängen wiederholt. Beide Karten blieben bei zwölf Prüfungen aus. Der Cerbo meldete beide Geräte ab und nach Wiederanschluss ohne Prozesswechsel wieder an.

### Gemeinsamer CAN-Prüfstand · 20.12.2026 · 250 kbit/s

- PCAN-USB, Dimmer Rev. 0.5 (6497EE9F, App 0.2.7-dev, Adresse 40, Bank 0), Relaiskarte Rev. 0.21 (843A6195, App 0.1.6-dev, Adresse 41, Bank 1) und Venus OS mit dbus-n2k-dimmer 1.15-dev. Beide Apps mit NMEA2000-STM32 f7cd7b1. Getrennte D-Bus-Dienste, je vier Kanäle. Dimmer Typ 2 und Relais Typ 1. In sieben Sekunden pro Karte 28 Kanalberichte, vom Dimmer zusätzlich 28 Messwerte.
- PGN 127502 über PCAN auf Bank 1 nur K1 ein und aus. PGN 127501 beider Geräte und GX-D-Bus zeigten nur das Relais aktiv. Anschließend auf Bank 0 nur CH1 bei bisherigem Wert 27 % ein und aus. Bestätigung über CAN, D-Bus und COM9. Alle Relais blieben aus. Keine elektrische Kontaktmessung. CH1 war über unlock 1 temporär freigegeben. Nach normalem Dimmer-Neustart Sperre erneut aktiv, beide Banken aus. Keine Änderung an Kanalparametern oder Startoptionen.
- An Dimmer CH1 war laut Anwender eine kleine Test-LED angeschlossen. UART meldete bei 27 % 127 mA, Spitze 160 mA, aus wieder 0 mA. Keine externe Strommessung.
- SW4 auf Relaiskarte bestückt. Beim Einschalten gedrückt gehalten und beim HB-Doppelblinken losgelassen. Über PGN 126996 an Adresse 41 erst CAN Relay Bootloader 0.1.0, nach 29 s zwischen den Stichproben wieder CAN Relay 0.1.6-dev. Keine Updatekommandos. Alle 22 Statusabfragen beim Dimmer während des Bootloader-Zeitfensters zeigten Bank 0 aus. Abschluss über CAN und Cerbo bestätigt, beide Geräte verbunden und alle acht Kanäle aus.

### Gemeinsame NMEA2000-Bibliothek

- NMEA2000-STM32 f7cd7b1 auf feature/tx-backpressure. Relais-Submodul und tools/ci/nmea2000.ref auf denselben Commit wie die lokale Dimmer-Bibliothek gesetzt. Vier Bibliothekstests einschließlich Cerbo, 14 Dimmer-Hosttests und je 14 Relaistests mit und ohne UART sowie beide CAN-Updatesimulationen bestanden. Dimmer-Hardware und gemeinsamer Cerbo-Treiber dbus-n2k-dimmer unverändert.
- Automatische Kanal- und Schaltmeldungen sowie Heartbeat werden erst bei verfügbarem Treiber gesendet. Je Kanal bleibt der neueste Messwert vorgemerkt. Ein blockierter Sendeversuch wird frühestens im nächsten Millisekundentick wiederholt. Explizite Nachrichten und Antworten behalten ihre Reihenfolge. Bereits vom CAN-Controller übernommene Frames können bei Wiederanschluss noch gesendet werden.
- 0.1.6-dev per CAN auf 843A6195 übertragen, 27240 Byte in 5,4 s. LDIMG SHA256 b9f416ddedff087e2bf3284424e2a53085efd716e37fd7f7904368f5d731cbbf. Flashvergleich über SWD bestanden. Installierter Bootloader 0.1.0 unverändert. Neu gebaute SWD-Pakete enthalten auch im Bootloader die neue Bibliothek. Kein Produktionspaket und kein Release.

### Prüfstand Rev. 0.21 · App 0.1.6-dev

- Alle Relais aus, Startoption off. Vor Trennung tx_full 0. Bei physisch getrenntem CAN vier SWD-Stichproben über 65 s mit tx_blocked=1, reports_pending=0x0F, tx_count=0 und tx_full=0. UART bestätigte alle Ausgänge aus. Während einer passiven 5-s-Messung kein CAN-Frame.
- Nach Wiederanschluss bei aktivem PCAN ohne Reset Adresse 41, zehn Statusabfragen erfolgreich, tx_blocked=0, reports_pending=0, tx_count=0, tx_full=0. UART meldete EEPROM ok und alle vier aus. Erste passive Beobachtung 39 Frames PGN 127500 in etwa 2 s, Ursache offen. In einer späteren Messung nach der ersten Gruppe siebenmal vier Kanalberichte im Sekundenabstand. Keine Garantie gegen Wiederholungen bereits im Controller befindlicher Frames.
- Anwender meldete getrennt 18 mA und verbunden 12 mA mit langer HB. Die Differenz von 6 mA bleibt zu untersuchen. Ohne aktive PCAN-Sitzung zeitweise erneut tx_blocked=1, bei der Teilnehmerabfrage fehlten 200, 201 und 225.
- Nach Wiederanschluss des Cerbo waren die Adressen 200, 201 und 225 wieder sichtbar. Nach Schließen des PCAN tx_blocked=0, reports_pending=0, tx_count=0, tx_full=0. Venus OS can8 mit 250 kbit/s, keine RX/TX-Fehler bei der Kontrolle. Gemeinsamer Treiber dbus-n2k-dimmer 1.15-dev. D-Bus meldete CAN Relay 0.1.6-dev, Connected=1, viermal Type=1, ValidTypes=2, State=0, Status=0, StartupState=0. Keine Änderung der Cerbo-Konfiguration.

## Rückblick 0.1.5 · feature/relay-hold-pwm

- [x] TIM2 vor dem ersten Einschalten erneut freigeben. Bei aktiver PWM prüft die Hauptschleife Freigabe und Priorität. Eine Korrektur lässt das Anzugsintervall, den Zählerstand und anstehende Timerereignisse unverändert. UART prüft die USART2-Freigabe. 200 ms Anzug, 20 kHz und 50 % Halte-PWM bleiben unverändert.
- [x] Bei ausbleibenden Update-Interrupts ab 3 ms bei 20 kHz volle Ansteuerung nur der eingeschalteten Spulen, ERR und erneuter Start von TIM2. Rückkehr zur PWM bei wieder laufenden Interrupts. Hosttests simulieren Freigabeverlust, Timerstillstand, Ticküberlauf und Wiederanlauf. Mit und ohne UART jeweils 14 Tests und CAN-Updatesimulation bestanden.
- [x] 0.1.5-dev per CAN auf Rev. 0.21, S/N 843A6195, übertragen. 26968 Byte in 5,3 s. LDIMG SHA256 390fdb4e569d448291ea4270436c96f91e9fb91666caade3ac2b823bb63d40f5. Bootloader 0.1.0, UID, Manifest und App per SWD abgeglichen.
- [x] K1 lastfrei über CAN nach mehreren CubeProgrammer-Hotplug-Zugriffen eingeschaltet und im Betrieb erneut per SWD gelesen. Anzugszähler 0, Halte- und Aktivmaske jeweils 0x1000. Bei drei Stichproben stieg coil_irq_updates von 29028 über 64390 auf 121377, coil_irq_repairs von 5 über 15 auf 20. Damit ist eine Störung der NVIC-Konfiguration während der Zugriffe belegt. Der gemeinsame Zähler unterscheidet Freigabe und Priorität nicht. coil_irq_stalls jeweils 0, ERR bei Kontrolle aus. Kurze PWM-Unterbrechungen bleiben ohne Oszilloskop offen.
- [x] Abschaltung über CAN, PB12 bis PB15 Low, TIM2 gestoppt. UART-Status auf COM9 nach Hotplug erfolgreich, EEPROM ok. Nach abschließendem Reset CAN-Adresse 41, gültiges Image, Startoption off und alle Relais aus.
### EEPROM und CAN-Ausfall · 0.1.5-dev · ohne Last

- [x] EEPROM-Wiederherstellung nach Unterbrechung der 12-V-Versorgung bestanden. Bei zunächst ausgeschalteten Kanälen Startoption last aktiviert und K1 und K3 eingeschaltet. Mehr als 2 s Speicherverzögerung abgewartet. Der Anwender bestätigte das erneute Anziehen zweier Relais. UART-Startmeldung auf COM9 erfasst. Ohne neuen Schaltbefehl meldeten CAN (PGN 127501, Bank 1, 0x11) und UART genau K1 und K3 ein, K2 und K4 aus. EEPROM ok, Startoption last. Kein Stromwert für diesen Neustart erfasst.
- [x] Startoption wieder auf off gesetzt und per CAN und UART bestätigt. Für den Ausfalltest K2 und K4 eingeschaltet, K1 und K3 aus (0x44).
- [x] CAN physisch getrennt bei weiterlaufenden 12 V. Über 5 s keine Frames am PCAN. Zwei UART-Abfragen bestätigten weiterhin nur K2 und K4 ein. Anwender meldete kurze HB-Impulse, ERR aus, 26 mA und keinen Klick. Nach Wiederanschluss ohne Reset lange HB-Impulse, 21 mA, kein Klick. Firmware antwortete auf Adresse 41 mit 0x44, auch bei zehn Folgeabfragen. Kontakte wurden nicht elektrisch überwacht.
- [x] Abschließend per CAN alle Ausgänge ausgeschaltet. Bank 1 bestätigte 0x00, COM9 meldete alle vier aus, start=off und EEPROM=ok.
- [x] Diagnose bei fehlender CAN-Bestätigung unter 0.1.5, Nachtest siehe 0.1.6. tx_full vor Trennung 0, während der Trennung 139286 und 680543, nach Rückkehr stabil bei 1709145. Keine Adresskonflikte, fehlerhaften Nachrichten oder RX-Timeouts laut UART. n2k_send zählt bei Platzmangel jeden erfolglosen Einreihversuch. n2k_poll versucht ausstehende Meldungen in der Hauptschleife erneut. Der Zähler ist kein Maß für die Zahl verlorener CAN-Frames. Wiederholrate, mögliche veraltete Meldungen nach Rückkehr und 5 mA Stromdifferenz separat untersuchen.

### Lastfreier 10-Minuten-Test am 20.12.2026 · 0.1.5-dev · 12 V

- [x] Ruhestrom 12 mA. K1 einzeln für 10 s über CAN geschaltet, 16 mA Gesamtstrom, keine Auffälligkeiten. Aus vor dem Vierkanaltest bestätigt.
- [x] K1 bis K4 gemeinsam von 11:14:06 bis 11:24:06 eingeschaltet. 600 s bei 50 % Halte-PWM nach 200 ms Anzug. Anfangs 32 mA und ERR aus, in der letzten Minute 31 mA. Laut Anwender keine erkennbare Erwärmung, ca. 25,5 °C. Rechnerische Leistungsaufnahme der Karte bei 12 V ca. 0,38 W zu Beginn und 0,37 W am Ende.
- [x] Nach der Einschaltbestätigung 299 Statusabfragen im Abstand von 2 s über PGN 127501. Durchgehend Bank 1 mit Zustandsbyte 0x55. Nach Abschaltung 0x00 bestätigt. UART auf COM9 meldet K1 bis K4 aus, Startoption off, EEPROM ok, Adresse 41.
- [ ] Der Test erfasst den gemeldeten Schaltzustand. Mechanische Kontakte und PWM-Signal wurden während des Laufs nicht separat gemessen. Kontaktprüfung, PWM-Timing unter Buslast, längerer Temperaturtest bleiben offen. Keine Freigabe für Lastbetrieb. VS-Code-Tasks nutzen 0.1.5-dev. Produktion und GitHub-Release unverändert.

## Rückblick 0.1.4 · feature/relay-hold-pwm

- [x] Messreihe auf Wunsch beendet. Reguläre App mit und ohne UART mit unabhängiger Anzugszeit für K1 bis K4. [Defines](app/relay_config.h) für 20000 Hz, 200 ms volle Ansteuerung und 50 % Halte-PWM. Keine Änderung der binären CAN-Schaltbefehle. Separater K1-Prüfstand bleibt getrennt.
- [x] HB wie beim Dimmer mit 100/1900 ms ohne bestätigte Kommunikation und 800/200 ms bei gültiger Adresse und bestätigter Übertragung innerhalb der letzten 3 s. Error-Passive und Bus-off löschen die Bestätigung. ERR zeigt fehlende NMEA-Bereitschaft, EEPROM-Fehler und zusätzlich einen fehlgeschlagenen Timerstart an.
- [x] Je 14 Hosttests mit und ohne UART bestanden, darunter simulierte TIM2-Register, versetztes Zuschalten, erneute Ein-Befehle, Ausschalten, Bootloader-Stopp, alternative Defines und HB-Zeitüberlauf. Beide Updates im CAN-Simulator bestanden. Prüfbuild kompiliert. Kein Release.
- [x] App 0.1.4-dev aus Commit 83b467c per CAN auf das Muster übertragen. 26712 Byte in 5,3 s. Nach dem Neustart Adresse 41, Image gültig, Bootloader 0.1.0 unverändert. SWD-Abgleich von Bootkennung, UID, Manifest und App erfolgreich. Zwei fortlaufende CAN-Sendebestätigungen im HB-Status, ERR an PA6 Low. Startoption off, alle vier Kanäle laut CAN und PB12 bis PB15 aus. Keine Relais geschaltet. Ergebnisse zur integrierten Halte-PWM siehe unten.
- [x] Sichtprüfung HB und ERR am Muster mit 0.1.4-dev bestanden. Bei aktivem CAN langes Leuchten mit kurzer Pause. Nach physischer CAN-Trennung bei weiterlaufender Versorgung kurze Blitze und ERR aus. SWD zeigte N2K_READY und keine aktuelle Sendebestätigung (Alter über 26 s). Nach Wiederanschluss ohne Reset wieder lange HB-Impulse, ERR aus, neue Sendebestätigungen im Sekundenabstand. Adresse 41, Bank 1, alle Ausgänge aus. Die Impulszeiten wurden optisch beurteilt, nicht instrumentell gemessen.
- Damaliger Stand der Werkzeuge. Produktionsstation 1.14.0 enthält weiter die früheren Pakete. VS-Code-Flash-Tasks bauen 0.1.4-dev.

### Integrierte Halte-PWM · 0.1.4-dev · alle vier Relais ohne Last

- [x] Nach Neustart ohne SWD-Hotplug während der Schaltfolge alle sechs Sekunden einen weiteren Kanal per CAN eingeschaltet. PGN 127501 meldete für Bank 1 die Zustandsbytes 01, 05, 15 und 55 hex. Am Netzteil abgelesene Gesamtströme 17 mA (K1), 22 mA (+K2), 27 mA (+K3), 32 mA (+K4). Keine Auffälligkeiten laut Anwender. Abgeschaltet nach acht Sekunden mit allen vier Kanälen.
- [x] Gleichzeitiges Einschalten mit PGN 127502, nach sechs Sekunden erneut Ein, nach zwölf Sekunden Aus. Zweimal durchgeführt. Beide Ein-Befehle wurden jeweils mit 55 hex bestätigt. Bei der Wiederholung 32 mA und kein zweiter sichtbarer Anstieg. Kurzzeitige Spitzen unterhalb der Auflösung der Netzteilanzeige bleiben offen. Nach dem letzten Neustart nur CAN verwendet. Endzustand Bank 1 alle aus, Startoption off.
- [x] **SWD-Hotplug-Befund vor der Korrektur in 0.1.5.** Bei zwei Versuchen nach CubeProgrammer-Hotplug blieb der Anzugszähler von K1 auf 4000, die Haltemaske war null. TIM2 zählte bei DIER 3 und gesetzten Statusflags, das per SWD gelesene NVIC ISER1 war null. K1 sofort nach Befund per CAN ausgeschaltet, PB12 bis PB15 Low bestätigt. Nach Reset ohne vorherigen Hotplug war der Anzugszähler bei der ersten Abfrage null und die Haltemaske 0x1000. Ein Zusammenhang mit dem Debugzugriff ist plausibel, die Ursache noch offen. Bei 0.1.4 nach SWD-Zugriff im ausgeschalteten Zustand neu starten und laufende Messungen nur über CAN und externe Instrumente beobachten.

## Gerätestand nach der K1-Messreihe

**Vor dem Update auf 0.1.4-dev:** App 0.1.2-dev und Bootloader 0.1.0, alle vier Ausgänge aus, Startoption off. Die Prüf-App 0.1.3-bench ist separat baubar. Die frühere 0.1.2-dev schaltet die Spulen weiterhin mit voller Spannung. Der veröffentlichte [Release v0.1.0](https://github.com/djalex95/CAN_RELAY_CARD_FW/releases/tag/v0.1.0) bleibt unverändert. Kein neuer Release vor Abschluss der Prüfungen.

| Bereich | Ergebnis |
|---|---|
| Entwicklung | Branch feature/relay-bench, CubeMX2, gemeinsame NMEA2000-STM32-Bibliothek, kein Bluetooth. [VS Code, UART, Build und Recovery](README.md). Produktion 1.14.0 bleibt lokal. |
| Prüfstand | Stromversorgung und UART-Schaltbefehle erprobt. Alle vier Relais hörbar geschaltet. Taster optional und am Muster unbestückt. |
| CAN und EEPROM | 250 kbit/s, Adresse 41, Bank 1. PGN 127500, 127501 und 127502 geprüft. Letzten Zustand nach Reset wiederhergestellt, danach off geprüft. K2 hielt beim Ausfall der einzigen Gegenstelle. |
| Bootloader | CAN-Update und Wiederherstellung nach Abbruch bei 30 % ohne Taster erfolgreich. App und Bootkennung über SWD verglichen. |
| Cerbo | [Treiber 1.15-dev](https://github.com/djalex95/dbus-n2k-dimmer/tree/feature/relay-auto) erkennt die Karte automatisch. Ein/Aus auf vier Kanälen, Namen am GX, gemeinsame Startoption im EEPROM der Karte. |
| K1 ohne Last | Bei 35 % Halte-PWM 13–14 mA statt 33 mA am 12-V-Eingang. Durchgang von COM nach NO im Kurztest bestätigt. Ersparnis 228–240 mW bei einem aktiven Relais. |

### Vierte K1-Messreihe · 50 bis 35 % mit Durchgangsprüfer

Fortsetzung am lastfreien Muster bei 12 V. Referenz aus der unmittelbar vorherigen Reihe mit 11 mA in Ruhe und 33 mA bei voller Ansteuerung. Nach 200 ms Vollansteuerung jeweils 5 s Halte-PWM mit nominell 20 kHz. Netzteilstrom und COM–NO vom Anwender beobachtet.

| Haltestufe | Eingangsstrom | Eingangsleistung | Ersparnis gegenüber 100 % | COM–NO |
|---|---:|---:|---:|---|
| 50 % | 16 mA | 192 mW | 204 mW | OK |
| 45 % | 15 mA | 180 mW | 216 mW | OK |
| 40 % | 14–15 mA | 168–180 mW | 216–228 mW | OK im zweiten Lauf |
| 35 % | 13–14 mA | 156–168 mW | 228–240 mW | OK |

Bei 40 % wurde der erste Lauf ohne Ablesung wiederholt. Bei 35 % blieb der Kontakt bis zum Abschalten geschlossen. Der Gesamtverbrauch sank um rund 58–61 %, der Verbrauch oberhalb der Ruheaufnahme um rund 86–91 %. Das sind Werte am Netzteileingang. Bei nur 2–3 mA Differenz zum Ruhestrom fällt die Ablesegenauigkeit besonders ins Gewicht. Die Abfallgrenze wurde nicht erreicht. Für die Auswahl einer Betriebsstufe fehlen längere Halteversuche mit Temperatur- und Kontaktmessung sowie Vergleichswerte der anderen Relais.

Prüfbuild 0.1.3-bench mit LDIMG-SHA256 b0f4f05ed6f10409a309e591a439de222af0e8ad8904d4b59ba5115d6a214aed. Fünf Läufe über ST-LINK mit je 104000 High- und 100000 Low-Abtastungen, keine verpassten Vergleichsereignisse gemeldet. CAN-Status nach jeweils rund 5,2 s wieder aus. Elf Hosttests bestanden. Nach dem Versuch 0.1.2-dev per CAN wiederhergestellt und per SWD verifiziert. Startoption off, alle vier Kanäle aus.

### Dritte K1-Messreihe mit Durchgangsprüfer

Nach erneutem Anschluss der Karte bei 12 V zunächst 11 mA Ruhestrom gemessen. Die Referenz dieser Reihe beträgt 33 mA bei voller Ansteuerung. Die früheren Messungen mit 32 mA Referenz bleiben separat dokumentiert. K1 ohne Last, 200 ms voller Anzug, dann 5 s Haltephase bei nominell 20 kHz. Pro Stufe ein Lauf. Der Anwender hat den Netzteilstrom abgelesen und COM–NO mit dem Durchgangsprüfer überwacht.

| Haltestufe | Eingangsstrom | Eingangsleistung | Ersparnis gegenüber 100 % | COM–NO |
|---|---:|---:|---:|---|
| Aus | 11 mA | 132 mW | – | offen |
| 100 % | 33 mA | 396 mW | – | OK |
| 70 % | 21 mA | 252 mW | 144 mW | OK |
| 65 % | 20 mA | 240 mW | 156 mW | OK |
| 60 % | 18–19 mA | 216–228 mW | 168–180 mW | OK |
| 55 % | 17–18 mA | 204–216 mW | 180–192 mW | OK |

OK bedeutet hörbar durchgehender Kontakt während der Ansteuerung, danach wieder offen. Kurze Unterbrechungen unterhalb der Ansprechzeit des Prüfers, Kontaktkraft, Spulenstrom und Erwärmung sind damit nicht beurteilt. Bei 55 % sank der Gesamtverbrauch der Karte im Haltezustand um 45–48 %. Bezogen auf die 22 mA oberhalb des Ruhestroms bei 100 % sank der zusätzliche Verbrauch um 68–73 %. Die Haltegrenze wurde nicht ermittelt. Gegenüber 60 % überlappen sich die Messbereiche.

Prüfbuild 0.1.3-bench mit LDIMG-SHA256 81205ffef12c13507ab1efbe3140d26a2cfe2d24df7c9e4f1d436ae527ce451f. Auslösung per ST-LINK. Pro Lauf 104000 High-Abtastungen, bei reduzierter PWM jeweils 100000 Low-Abtastungen, keine verpassten Vergleichsereignisse gemeldet. PGN 127501 jeweils nach rund 5,2 s wieder aus. Alle elf Hosttests bestanden. Nach der Messreihe bytegleiche 0.1.2-dev über CAN wiederhergestellt, Bootkennung und App per SWD verifiziert. Startoption off, alle vier Ausgänge Low.

### Zurückgestellte Prüfungen vor einer Freigabe

1. Stabilität und Temperatur bei 100 % und reduzierter Haltestufe über längere Zeit vergleichen. Für die Versuchsreihe Spulenstrom und Kontaktunterbrechungen zeitaufgelöst erfassen. J9-Verbindung überprüfen.
2. K2 bis K4 separat prüfen. Der derzeitige Kurztest ist auf K1 beschränkt. Keine der reduzierten Stufen ist für Lastbetrieb freigegeben.
3. Vor Festlegung einer Haltestufe alle vier Kanäle, Spannungs- und Temperaturbereich, Vibration, Erwärmung und Lastbetrieb prüfen. Die bisherige Strommessung belegt keine bestimmte Temperaturreduktion.
4. Direkten VS-Code-SWD-Flash und Debug-Attach, Cerbo-Oberfläche und gemischten Bus mit Dimmer prüfen. Offene Einzelprüfungen stehen im folgenden Verlauf.

## K1 · PWM-Prüfstand 0.1.3-bench · kein Release

Rev. 0.21, K1 ohne Last, 12 V. Bestückung nach Projektunterlagen TE PE014005, 5 V, 125 Ohm, 200 mW. Nennwerte laut [Datenblatt](https://datasheet.octopart.com/PE014005-TE-Connectivity-datasheet-38007686.pdf). Tatsächliche Spulentemperatur, Kontaktkraft und Stromverlauf wurden nicht gemessen. 200 ms Vollansteuerung, dann 5 s bei nominell 20 kHz. Strom am Netzteil durch den Anwender abgelesen.

| K1 | Strom gesamt | Leistung gesamt | Mehrleistung gegenüber Ruhe | Ersparnis gegenüber 100 % |
|---|---:|---:|---:|---:|
| aus | 11 mA | 132 mW | – | – |
| 100 % | 32 mA | 384 mW | 252 mW | – |
| 90 % | 28 mA | 336 mW | 204 mW | 48 mW |
| 80 % | 24 mA | 288 mW | 156 mW | 96 mW |
| 75 % | 22–23 mA | 264–276 mW | 132–144 mW | 108–120 mW |
| 70 % | 20–21 mA | 240–252 mW | 108–120 mW | 132–144 mW |

- Zweite Messreihe am selben Muster mit erneut bestätigten 12 V und 11 mA Ruhestrom. Alle vier zuvor aktiven Ausgänge vor dem Test ausgeschaltet. Gegenüber dem Mehrverbrauch bei 100 % (252 mW) spart 75 % rund 43–48 % und 70 % rund 52–57 %. Der Gesamtverbrauch der Karte mit K1 sank bei 70 % um rund 34–38 %. Die Bereiche folgen aus der Netzteilanzeige.
- Prüfimage der zweiten Messreihe mit LDIMG-SHA256 8effe50cb8c991e88edc37b3e455622e7fdde8884a23bafb4573cfc624c822c2. Auslösung per ST-LINK. Bei 75 % und 70 % je 104000 High- und 100000 Low-Abtastungen, keine gemeldeten verpassten Vergleichsereignisse. CAN-Rückmeldung nach jeweils rund 5,2 s wieder aus. Für 70 % hat der Anwender sauberes Halten bestätigt. Für 75 % liegt nur die Stromangabe vor. Keine elektrische Kontaktüberwachung. Keine Temperaturmessung. Reguläre 0.1.2-dev bytegleich, elf Hosttests bestanden, per CAN wiederhergestellt und per SWD geprüft. Startoption off und alle Ausgänge Low.

- Bei 80 % sank die Gesamtaufnahme gegenüber 100 % um 25 %, der Mehrverbrauch gegenüber Ruhe um rund 38 %. Die Eingangsmessung enthält auch Wandlerverluste, Anzeigen und MCU-Aktivität. Keine direkte Aussage über die Spulenverlustleistung.
- Drei saubere Ein- und Ausschaltvorgänge laut Anwender im ersten Durchlauf. COM9 ließ sich öffnen, lieferte aber keine Antwort und der RX-Zähler blieb unverändert. Auslösung per ST-LINK über das RAM-Testfeld. Nach Korrektur des Timerstarts und der Rücklesezeit für das Testfeld bei allen drei Stufen jeweils 104000 High-Abtastungen und bei 90/80 % jeweils 100000 Low-Abtastungen. Keine verpassten Vergleichsereignisse gemeldet. PGN 127501 jeweils ein und nach rund 5,2 s aus. PB12 bis PB15 danach Low.
- Für die Serienentscheidung alle vier Kanäle mit Kontaktüberwachung, Spulenstrom, Temperatur bis zum Beharrungszustand, Versorgungstoleranzen, Vibration und Abschaltverhalten prüfen. [TE-Hinweise zur Spulenleistungsreduzierung](https://www.te.com/en/products/relays-and-contactors/electromechanical-relays/intersection/dc-relay-coil-power-reduction-options.html) beachten. Keine der reduzierten Haltestufen ist für den Betrieb freigegeben. Taster laut Anwender optional. Lastversuch offen.
- [x] CAN-Abbruch bei 7936 von 26120 Byte ohne FINISH und ohne ABORT. Nach Reset BOOT_WAIT, Image ungültig, GPIOB für alle Relais Low. Wiederherstellung der 0.1.2-dev in 5,2 s ohne BTN4 mit anschließendem SWD-Vergleich.
- [x] Lokales Treiberskript 1.15-dev auf Venus OS v3.85 getestet. Bei leerem EXTRA automatische Erkennung aller vier Schalter, Type 1 und ValidTypes 2. Gemeinsame Startoption am GX von 0 auf -1 und zurück, temporärer K1-Name entfernt. Namen bleiben GX-lokal. Sicherung von Skript und Konfiguration im Ordner before-auto-20261220-013622 unter /data/setupOptions/dbus-n2k-dimmer. Kein Paket-Release.
- [x] Reguläre UART-App nochmals gebaut. Elf Tests bestanden. Das Stationspaket für 0.1.2-dev blieb bytegleich. Nach der Messreihe reguläre 0.1.2-dev per CAN wiederhergestellt und über SWD verifiziert. Alle vier Ausgänge aus, Startoption off.

## Cerbo-Testplatz · Venus OS v3.85 · bisherige Konfiguration 1.14

- [x] dbus-n2k-dimmer v1.14 auf can8 mit 250 kbit/s. Vorher wurden alle vier Kanäle als Dimmer angelegt. Bestehende Konfiguration unter /data/setupOptions/dbus-n2k-dimmer/ gesichert (config.before-relay-20261220-013052). In config nur EXTRA um vier --relay-channel-Argumente für den NMEA-NAME des Musters ergänzt. Treiberdienst neu gestartet.
- [x] Produkt CAN Relay, DeviceInstance 53, Connected 1. Für alle vier Kanäle Settings/Type 1 und Settings/ValidTypes 2. Über D-Bus jeden Ausgang einzeln eingeschaltet und ausgeschaltet. State/Status wechselte jeweils von 0/0 auf 1/9 und zurück. Unabhängige PCAN-Aufzeichnung von PGN 127501 ergab 01 00 04 00 10 00 40 00 hex als Folge der Zustandsbytes. Abschließend alle vier Ausgänge aus, GPIOB IDR und ODR für PB12 bis PB15 Low, Startoption off.
- [x] Lokal 233 Treiber- und 140 Codec-Prüfungen ohne Fehler. [Einrichtung weiterer Karten](README.md#cerbo-gx).
- [ ] Darstellung im grafischen Switch-Panel und Kontaktfunktion separat prüfen. Mit Treiber 1.14 gilt die manuelle Zuordnung nur für dieses Muster. Ab 1.15-dev automatische Zuordnung.

## CAN am Muster · 0.1.2-dev

- [x] Isolierter Prüfbus ohne Last, PCAN_USBBUS1 mit 250 kbit/s. Ein Teilnehmer auf Adresse 41, Bank 1. Address Claim und PGN 126996 bestätigen Produkt 2002, CAN Relay, Rev. 0.21 und App 0.1.2-dev. Seriennummer mit dem Muster abgeglichen. INFO meldet Boot 0.1.0, gültiges Image mit 26120 Byte und keinen ECC-Fehler. Startoption off gelesen.
- [x] PGN 127502 jeweils nur für einen Kanal gesendet. PGN 127501 meldete für K1 bis K4 in Byte 2 nacheinander 01, 04, 10 und 40 hex, nach jedem Ausschalten 00. Abschließende ISO-Abfrage bestätigte 01 00 FF FF FF FF FF FF. PCAN-Status 0. Die Meldungen bestätigen die Sollwerte. Mechanische Kontakte separat messen.
- [x] PGN 127500 für alle vier Kanäle empfangen. Beim Öffnen des Adapters zunächst gehäufte Meldungen, anschließend etwa eine Meldung je Kanal und Sekunde. Beim Wiederverbindungstest auf angestaute Meldungen achten.
- [x] Der Anwender hat K1 bis K4 nacheinander klicken gehört. Kontakte unter Last wurden nicht geprüft.
- [x] Über CAN startup last gesetzt und K1 eingeschaltet. Nach drei Sekunden entsprach der gespeicherte Wert 2. Nach ST-LINK-Reset meldete die Karte last und K1 ein. K1 ausgeschaltet und startup off gesetzt. Nach zweitem Reset waren alle vier Ausgänge aus, Speicherfehlerflag 0.
- [x] Ausfall des einzigen CAN-Gegenübers simuliert. Bei eingeschaltetem K2 PCAN geschlossen. Nach fünf Sekunden bestätigten PB12 bis PB15 in IDR und ODR weiterhin nur K2 aktiv. Nach Wiederverbindung bestätigte PGN 127501 denselben Zustand. K2 per CAN ausgeschaltet, alle vier Pins Low. Kein erzwungener Bus-off und keine physische Leitungsunterbrechung.
- [x] Erstes reales CAN-Update am lastfreien Muster mit derselben 0.1.2-dev. LDIMG vorab per SHA-256 abgeglichen. Bootloader 0.1.0 löschte und schrieb die App. 26120 Byte in 5,1 s übertragen und bestätigt. App danach auf Adresse 41, Image gültig, kein ECC-Fehler gemeldet. Per SWD Bootkennung, UID-Bindung, Manifest und App mit dem lokalen Build verglichen. Startoption off und PB12 bis PB15 Low.
- [ ] UART gegen CAN-Rückmeldung und lokalen Betrieb bei fehlender Gegenstelle separat prüfen.

## VS Code und CAN-Prüfstand

- [x] Anwender bestätigt die Tests der 0.1.2-dev. UART und Startverhalten am Muster erprobt. Taster und Lastbetrieb bleiben offen.
- [x] Ordner CAN_RELAY_FW im lokalen LED_DIMMER_FW-Workspace ergänzt. [Entwicklungsablauf](README.md#entwicklung-in-vs-code) mit UART-Build, SWD-App-Update, Debug-Attach, CAN-Info, Startoption, Schaltstatus und CAN-Update. Release und Produktionspaket unverändert.
- [x] UART-Build erzeugt dieselbe Paketprüfsumme wie Station 1.14.0. Geprüft wurden SWD-Schreibbereich und Ablehnung von falschem Bootloader, UID oder CRC am simulierten Ziel sowie die Dekodierung von PGN 127501.
- [ ] Erster direkter SWD-Flash und Debug-Attach am Gerät stehen aus. Nach Reset version und stat prüfen.
- [x] PCAN-USB nach Anschluss erfolgreich geprüft. Die Buswarnung vor Anschluss trat beim Schalttest nicht mehr auf.

## Interaktive UART-Shell 0.1.2-dev · lokaler Prüfstand

- [x] Am Muster mit 0.1.1-dev wurden die UART-Befehle und das Schalten der Relais vom Anwender bestätigt. Die Einzelprüfung der Kontakte und LEDs bleibt offen.
- [x] [Shell an J9](README.md#uart-prüfstand--j9) mit geräteseitigem Echo, acht Verlaufseinträgen, Cursor, Tab, Abbruch, ch, can und version. start off und start last nutzen dieselbe Speicherfunktion wie CAN. Station 1.14.0 enthält das Debug-Paket. Standardpaket und Bootloader bleiben 0.1.0.
- [x] Je neun Hosttests mit und ohne UART bestanden, darunter Tests für Eingabefehler, Verlauf, Bearbeiten, Schalten und EEPROM. CAN-Update mit dem Debug-Image simuliert. Laufzeitadressen der Startprüfung im ELF verglichen.
- [x] Shell und Startoption am Prüfstand laut Rückmeldung erfolgreich getestet.
- [ ] Isolierter Prüfbus mit 250 kbit/s. Bank und Adresse mit can prüfen, UART-Schaltvorgang in PGN 127501 beobachten, anschließend PGN 127502 senden und Sollwert, Kontakt sowie Rückmeldung vergleichen. Bei Busausfall Zustand prüfen. Erster CAN-Updateversuch erfolgreich, siehe Prüfprotokoll oben. Abbruch und Wiederherstellung ohne Taster bestanden. BTN4-Test optional.

## UART-Prüfstand nach Firmware 0.1.0

- [x] SW1 bis SW4 am Muster noch unbestückt. Separate App 0.1.1-dev für den [Test an J9](README.md#uart-prüfstand--j9). USART2 115200 8N1, Interrupt-Ringpuffer, Verwerfen fehlerhafter Eingaben bis Zeilenende und nicht blockierende Ausgabe. Alle Schaltbefehle verwenden n2k_set_output. Bootloader unverändert.
- [x] Neun Hosttests einschließlich Kommando-, Fehler- und Kanaltests. Produktionsmanifest und simuliertes CAN-Update mit 0.1.1-dev geprüft. 84 Stationstests und Paketprüfung von Campertronic Produktion 1.13.0 erfolgreich. Die lokale Station enthält das unveränderte Release und die Debug-Variante.
- [ ] K1 bis K4 einzeln, Kanal-LEDs, Kontakte und CAN-Status am Gerät prüfen. Der Tastertest bleibt bis zur Bestückung offen.

## CubeMX2 nach v0.1.0 · 16.12.2026

- [x] Branch feature/relay-cubemx2. Die IOC2 legt den Release-Build für STM32C552CET6 fest. PB12 bis PB15 sind GPIO-Ausgänge mit Startpegel Low. Die Timerbelegung TIM8/TIM12 entfällt. PA6 und PA7 starten Low, PA10 High. Die Taster bleiben Eingänge ohne internen Pull.
- [x] PSI nutzt HSE mit 8 MHz als Referenz für 144 MHz. CubeMX2 erzeugt mx_rcc.c identisch zum bisherigen manuell korrigierten Stand. GPIO-Quellen direkt aus dem Export übernommen. Keine Nachbearbeitung an GPIO oder Takt nötig.
- [x] Zwei unabhängige Exporte mit identischem Code. Die IOC-Kopien enthalten lokale Exportpfade und die Exporthistorie einen Zeitstempel. [Regenerierung](README.md#cubemx2-neu-generieren) über tools/cube_generate.py. App-Einstieg, Bootloader, CMake und Linkerlayout bleiben projektspezifisch.
- [x] Separater Build mit neuer GPIO-Initialisierung, CTest 8/8, C-Bootvalidator und simulierter CAN-Transfer erfolgreich. Bootloader bytegleich. App 23.264 statt 23.256 Byte. Die Entwicklungsimages tragen noch die Versionsnummer 0.1.0 und haben andere Prüfsummen als der veröffentlichte Stand. Tag, Release-Dateien und Produktionsstation 1.7.0 bleiben unverändert.
- [ ] GPIO-Startpegel und CAN-Timing auf der realen Karte prüfen.

## Umsetzung im Release v0.1.0

- [x] Ausgangspunkt df63190, Branch feature/relay-0.1.0. Hardwarestand f05033a. Vorlage CAN LED-Dimmer d291fc8 für A/B-Speicher, Bootloader und Updatewerkzeug. NMEA2000-STM32 als Submodul und in tools/ci/nmea2000.ref auf df43632a74efa7e46b3ad826c097bfc5a4954ad5 festgelegt. Kein Bibliotheks-Fork und keine Änderung am Dimmer.
- [x] CubeMX2 mit HAL2, 8-MHz-HSE und 144 MHz Systemtakt. Gegenüber dem Entwurf 250 statt 500 kbit/s. GPIO- und HSE-Korrekturen in generated/hal/mx_gpio_default.c und mx_rcc.c manuell ergänzt. Relais PB12 bis PB15 aktiv High. BTN1 bis BTN4 an PA8, PA9, PB2, PB10 aktiv Low. 30 ms Entprellung. Pro Druck einmal umschalten. BTN4 beim Reset reserviert für Recovery.
- [x] Heartbeat PA7, Fehler PA6 bei fehlender CAN-Bereitschaft oder Speicherfehler. FDCAN1 PA11/PA12, Standby PA10. Bus-off löst eine Neuinitialisierung mit einer Sekunde Wartezeit aus. Der Schaltzustand bleibt bestehen. Tasterlogik im Hosttest geprüft. Keine Bluetooth-, Dimm- oder PWM-Funktion.
- [x] NMEA-Gerät mit vier binären Kanälen, Produkt 2002, bevorzugter Adresse 41, Bank 1 und LEN 1. Hersteller 2042 und aus der UID abgeleitete 21-Bit-Nummer wie beim Dimmer für Tests. Keine garantierte Eindeutigkeit. PGN 127502, 127501, 127500 sowie Adressverwaltung und Heartbeat über die gemeinsame Bibliothek.
- [x] M24C04 an PB6/PB7, 100 kHz und Basisadresse 0x50. Zwei 256-Byte-Slots mit CRC und Commit-Marker. Leseabschnitte maximal 128 Byte wegen 20-ms-HAL-Timeout. NMEA-Einstellungen nach zehn Sekunden Ruhe. Startoption für alle Kanäle wie beim Dimmer über PGN 126720, Schema 1, Op 10/11. 1 bedeutet Aus, 0 bedeutet letzter Wert. Standard Aus. Letzte Zustände nach zwei Sekunden Ruhe. Bei ungültigem Speicher startet die Karte aus. Speicherfehler sperren weitere Schreibversuche bis zum Reset.
- [x] Bootloader 0.1.0 ab 0x08000000, UID-Datensatz ab 0x0800FFE0, Manifest ab 0x08010000, App 0.1.0 ab 0x08012000. Bootloader und App verwenden dieselbe Seriennummer. CAN-Schema 2 über PGN 61184 und 126720, Hardwarefeld 2, Produkt 0x524C0021. CRC32, Blockprüfung, Wiederholung, Commit zuletzt. Kein Dual-Image-Rollback. Nach abgebrochenem Löschen oder Schreiben kann ein erneutes Update nötig sein.
- [x] Lokale Produktionsstation 1.7.0 im separaten Projekt Campertronic-Production, Branch feature/relay-021. Vorlage enthält Bootloader und App. Die Station prüft Paket und Chip, bindet das Image an die UID, schreibt per SWD und prüft Rücklesen, VTOR und Hauptschleife. OTP bleibt leer. Die Station ist nicht Teil des öffentlichen Releases.

## Nachweise und Grenzen

- [x] STM32-Release für App und Bootloader gebaut. Acht lokale CTest-Prüfungen einschließlich Taster, CAN, EEPROM, Zeitüberlauf, falscher Images, Stromausfall im Flashmodell, Protokoll und Python-Updater. Das erzeugte Produktionsmanifest wurde zusätzlich vom C-Bootvalidator akzeptiert. Das echte Update-Image lief im CAN-Simulator von ENTER bis zur Versionsabfrage. Der Simulator führt die ARM-Binärdatei nicht aus.
- [x] 60 lokale Tests der Produktionsstation einschließlich simuliertem SWD, Paketprüfung, UID-Abweichung und blockierter Hauptschleife.
- [ ] Am Gerät GPIO-Startpegel, Quarz, Bus-Timing, EEPROM und Bootloader-Sprung messen. Während synchroner EEPROM-Schreibvorgänge pausiert die Hauptschleife. Empfangsverluste bei Buslast prüfen. Keine Freigabe für Betrieb mit Last. VIN-Messung, UART-Konsole und eigene Cerbo-Oberfläche sind kein Bestandteil dieses Teststands.

## Erstinbetriebnahme am Prüfplatz

- [x] Versorgungsspannungen und Stromaufnahme laut Rückmeldung in Ordnung. Keine Einzelmesswerte angegeben.
- [x] ST-LINK V3SET über SWD im Hotplug-Modus mit 1 MHz verbunden. Zielspannung 3,28 V, STM32C5x, Device ID 0x44E, Rev Y, 512 KiB Flash. Die Chipkennung allein unterscheidet die Platinenprofile nicht.

### Startprüfung 0.1.1-dev

- [x] Debug-App 0.1.1-dev und Bootloader 0.1.0 mit Station 1.13.0 geschrieben und verifiziert. Der anschließende Hotplug-Zugriff auf das UID-Register 0x08FFF800 scheiterte laut CubeProgrammer-Protokoll. Dies erklärt den zweiten Fehler. Beim früheren VTOR-Befund bleibt die Ursache offen.
- [x] Am laufenden Gerät nachgemessen. VTOR 0x08012000, Zähler fortlaufend, PB12 bis PB15 Low. Neue Leseprüfung der Station 1.13.1 zweimal ohne Reset erfolgreich. Gebundene UID, App-Inhalt, RAM-Version, Seriennummer und Zähler geprüft. Kein erneutes Flashen.
- [ ] Automatische Prüfung beim nächsten regulären Flashen beobachten. Kontakte separat prüfen.

### Erstprogrammierung Rev. 0.21 mit Produktion 1.12.0

- [x] App und Bootloader 0.1.0 geschrieben und zurückgelesen. Laut Produktionsprotokoll nach dem Stationsreset zunächst „VTOR abweichend“. Der damalige Registerwert wurde nicht aufgezeichnet.
- [x] Nach manuellem Neustart blinkt HB. Per SWD-Hotplug VTOR 0x08012000 und fortlaufenden Hauptschleifenzähler bestätigt (0xF5C7 auf 0xFA23). Alle vier Sollwerte und PB12 bis PB15 bei der Messung Low. Kein Speicherfehler gemeldet. Keine erneute Programmierung und kein weiterer Reset.
- [ ] Start unmittelbar nach Stationsreset separat untersuchen. Direkter UID-Leseversuch im laufenden Betrieb einmal fehlgeschlagen. Die UID im Bootdatensatz passt zum Produktionsprotokoll. Kontaktprüfung noch offen. CAN-Prüfung siehe oben.

## Ersttest ohne angeschlossene Lasten

1. [ ] ST-LINK mit NRST, Profil 2002 / 0.21, alle Taster frei. Flash- und Startprüfung protokollieren. Nach Kaltstart müssen alle Kanäle aus sein.
2. [ ] Optional nach Bestückung Taster einzeln kurz und lang betätigen. Pro Druck genau ein Wechsel. Kanal-LED und Kontakt separat prüfen.
3. [x] Adresse, Produkt und Schaltbefehle auf isoliertem Bus geprüft. PGN 127502 mit 01 FD FF FF FF FF FF FF schaltet nur Kanal 1 ein, 01 FC FF FF FF FF FF FF wieder aus. PGN 127501 für alle vier Kanäle bestätigt.
4. [ ] Zusätzlich zum PCAN-Ausfall die Leitung trennen, lokal umschalten und wieder verbinden. Adresskonflikt und Wiederanmeldung prüfen.
5. [ ] startup last setzen, Kanäle 1 und 3 einschalten, drei Sekunden warten, Versorgung neu starten. Anschließend startup off setzen und Neustart wiederholen. EEPROM-Fehler und Unterbrechung beim Speichern prüfen.
6. [x] CAN-Update mit 0.1.2-dev unterbrochen und nach Reset ohne Taster wiederhergestellt. Test mit finalem Release-Image bei Freigabe wiederholen.
