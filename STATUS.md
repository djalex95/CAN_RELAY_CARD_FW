# Arbeitsstand CAN-Relaiskarte – Firmware

Stand: 09.12.2026. Hinweise zum Klonen und zur Bibliothek in der `README.md`.

## Git

- `main` = `bdef532` („Initiales Firmware-Repo mit NMEA2000-STM32 als Submodule“), gepusht; keine offenen Änderungen.
- Submodule `lib/NMEA2000-STM32` auf `5572a94` (vor v0.2.0), Ref in `tools/ci/nmea2000.ref`.

## Inhalt

- Bisher nur Grundgerüst: `can_relay_card.ioc2` (STM32C5), Submodule, CI-Referenz. Noch kein Anwendungscode, keine CMake-Einbindung, keine Tests.
- Hardware: `../can_relay_card` (STM32C552CET6, 4 Relais, VE.Can).

## Offene Punkte

1. CubeMX2-Export erzeugen und CMake-Einbindung der Bibliothek anlegen (Vorlage: LED_DIMMER_FW, `firmware.cmake`).
2. Submodule auf NMEA2000-STM32 v0.2.0 (`24b249d`) anheben.
3. Anwendung: Relaissteuerung über Switch-Bank-Profil, Taster/LEDs, Persistenz (M24C04), ggf. Bootloader analog zum Dimmer.
4. Hosttests und CI aufsetzen.
