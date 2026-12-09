# Arbeitsstand CAN-Relaiskarte – Firmware

Stand: 10.12.2026. Hinweise zum Klonen und zur Bibliothek in der `README.md`.

## Git

- `main` = `691e129` („Submodule NMEA2000-STM32 und CI-Referenz auf v0.2.0 (24b249d)“), gepusht; keine offenen Änderungen.
- Submodule `lib/NMEA2000-STM32` auf `24b249d` (Tag v0.2.0), Ref in `tools/ci/nmea2000.ref` gleich.

## Inhalt

- Bisher nur Grundgerüst: `can_relay_card.ioc2` (STM32C5), Submodule, CI-Referenz. Noch kein Anwendungscode, keine CMake-Einbindung, keine Tests.
- Hardware: `../can_relay_card` (STM32C552CET6, 4 Relais, VE.Can).

## Anforderungen

Bisher bekannte Vorgaben (aus Hardware-README und Abstimmung). Ein ausführliches Anforderungsdokument wie beim Dimmer gibt es noch nicht; Detailverhalten siehe Ende dieses Abschnitts.

- Vier Relais (5-V-Spule) mit je einer Status-LED, einzeln schaltbar über CAN und über vier Taster am STM32.
- CAN: VE.Can / NMEA2000 über `djalex95/NMEA2000-STM32` (Submodule), Schaltbank-Profil (PGN 127501/127502).
- Persistenz über das EEPROM M24C04.
- Heartbeat-LED (LED_HB).
- Einsatz im 12-V-Bordnetz, Betrieb bis −20 °C.
- Debugzugang über Tag-Connect (J6).
- Bootloader ggf. analog zum Dimmer (noch nicht entschieden).

Noch nicht festgelegt: Tasterbedienung (Toggle, Doppeldruck, Halten), Zustand nach Versorgungsausfall, Verhalten bei CAN-Ausfall, Bootloader ja/nein und Update-Weg.

## Offene Punkte

1. CubeMX2-Export erzeugen und CMake-Einbindung der Bibliothek anlegen (Vorlage: LED_DIMMER_FW, `firmware.cmake`).
2. Anwendung: Relaissteuerung über Switch-Bank-Profil, Taster/LEDs, Persistenz (M24C04), ggf. Bootloader analog zum Dimmer.
3. Hosttests und CI aufsetzen.
