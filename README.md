# CAN-Relaiskarte – Firmware

Firmware für die 4-Kanal-CAN-Relaiskarte (STM32C5, NMEA2000/VE.Can).
Hardware: `../can_relay_card`.

## Klonen

```
git clone --recursive <repo-url>
# oder nachträglich:
git submodule update --init
```

## NMEA2000-Bibliothek

`lib/NMEA2000-STM32` ist ein Git-Submodule von
https://github.com/djalex95/NMEA2000-STM32 und auf einen festen Commit gepinnt
(siehe auch `tools/ci/nmea2000.ref`).

Bibliothek aktualisieren:

```
cd lib/NMEA2000-STM32
git fetch
git checkout <tag-oder-commit>
cd ../..
git add lib/NMEA2000-STM32
# tools/ci/nmea2000.ref auf denselben Commit setzen
git commit -m "NMEA2000-STM32 auf <version> aktualisiert"
```

Änderungen an der Bibliothek selbst werden im Bibliotheks-Repo committet und
gepusht, nicht in diesem Repo.

In CMake später z. B.:

```cmake
set(N2K_DIR "${CMAKE_CURRENT_LIST_DIR}/lib/NMEA2000-STM32" CACHE PATH "NMEA2000-Bibliothek")
```
