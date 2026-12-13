# ThinkNode M1: NFC-Hardwareanalyse

Stand: 2026-07-15

## Ergebnis

Der ThinkNode M1 kann in seiner vorhandenen Hardware keine NFC-Tags, Karten,
Smartphones oder YubiKeys lesen. Deshalb wurde bewusst kein
`ENABLE_NFC_DIAGNOSTICS`-Scanner implementiert.

Der verbaute nRF52840 besitzt eine NFCT-Peripherie. Das `T` steht für *Tag*:
Die Peripherie kann sich in einem von einem externen Reader erzeugten
13,56-MHz-Feld wie ein NFC-A-Tag verhalten. Sie enthält keinen Reader/Writer-
Feldtreiber und kann daher kein NFC-Feld zum Versorgen und Abfragen einer Karte
erzeugen.

Zusätzlich besitzt der ThinkNode M1 laut Herstellerunterlagen weder eine an
NFC1/NFC2 angeschlossene NFC-Antenne noch einen externen NFC-Reader-Chip.
Selbst die Tag-Emulation des SoC ist auf dem fertigen M1 daher nicht als
einsatzbereite Boardfunktion dokumentiert.

## Verifizierte Hardware

- MCU: Nordic nRF52840, Cortex-M4F, 1 MB Flash, 256 KB RAM
- LoRa: Semtech SX1262 über SPI
- GNSS: Quectel L76K über UART
- Display: 1,54-Zoll-E-Ink über SPI
- Flash: Macronix MX25R1635F über QSPI
- weitere Hardware: RTC, Buzzer, LEDs, Tasten, USB und SWD
- kein NFC-Frontend in Blockdiagramm, Komponentenliste oder Schnittstellenliste
- keine NFC-Antenne und kein NFC-Steckverbinder dokumentiert

Die festen NFC-Pads des nRF52840 wären P0.09/NFC1 und P0.10/NFC2. In der
M1-Boarddefinition sind dafür jedoch keine NFC-Symbole, Antennenparameter oder
Initialisierung vorhanden. Dass der generische Arduino-Pin-Index auch 9 und 10
enthält, belegt keine elektrische Herausführung dieser SoC-Pads.

## Gefundene Dateien und Definitionen

### Projekt

- `boards/thinknode_m1.json`
  - Target `nrf52840`, SoftDevice S140 6.1.1
  - als Konnektivität ist nur Bluetooth eingetragen
- `variants/thinknode_m1/variant.h`
  - LoRa-, Display-, GPS-, QSPI-, LED-, Tasten- und I2C-Pins
  - keine NFC-Pins und kein NFC-Frontend
- `variants/thinknode_m1/variant.cpp`
  - initialisiert Stromversorgung, Tasten, LEDs, TCXO und GPS-Standby
  - keine NFC-Initialisierung
- `variants/thinknode_m1/ThinkNodeM1Board.cpp`
  - initialisiert Boardbasis, I2C und SX1262-Stromversorgung
  - keine NFC-Initialisierung
- `variants/thinknode_m1/platformio.ini`
  - keine NFC-Library und keine NFC-Buildoption
- gesamter MeshCore-Quellbaum
  - kein PN532-, PN7150-/PN7160-, ST25-, MFRC522- oder NFC-Scanner-Code

### Mitgeliefertes nRF52-Framework

- `cores/nRF5/nordic/nrfx/hal/nrf_nfct.h`
  - beschreibt sich als HAL für die *Near Field Communication Tag (NFCT)*-
    Peripherie
  - enthält Tagzustände, Felderkennung und Type-2-/Type-4A-Tag-Antworten
- `cores/nRF5/nordic/nrfx/drivers/include/nrfx_nfct.h`
  - Low-Level-Treiber für dieselbe Tag-Peripherie
- `libraries/Bluefruit52Lib/examples/Hardware/nfc_to_gpio/`
  - Beispiel für die alternative GPIO-Nutzung der festen NFC-Pins
  - kein NFC-Reader-Beispiel

## Diagnosecode

Es wurde kein Diagnosecode hinzugefügt. Insbesondere wurde keine Ausgabe wie
`[NFC] Reader mode active` eingebaut, weil diese auf dem M1 technisch falsch
wäre. Ein Compile-Time-Schalter könnte die fehlende HF-Reader-Hardware nicht
ersetzen.

Die vorhandene MeshCore-Firmware, Secrets, Einstellungen, UICR-Konfiguration
und Flash-Inhalte wurden nicht verändert.

## Build des unveränderten M1-Targets

```bash
/Users/dirkehlert/.platformio/penv/bin/pio run \
  -e ThinkNode_M1_companion_radio_ble
```

UF2 erzeugen:

```bash
/Users/dirkehlert/.platformio/penv/bin/pio run \
  -e ThinkNode_M1_companion_radio_ble \
  -t create_uf2
```

Da kein Scanner implementiert wurde, erzeugt dieser Build keine NFC-Logs.

## Serielle Konsole

Zuerst den aktuellen Port bestimmen:

```bash
/Users/dirkehlert/.platformio/penv/bin/pio device list
```

Danach den Monitor mit 115200 Baud öffnen, beispielsweise:

```bash
/Users/dirkehlert/.platformio/penv/bin/pio device monitor \
  --port /dev/cu.usbmodem11101 \
  --baud 115200
```

Die konkrete Nummer des `usbmodem`-Ports kann sich nach einem Neustart oder
Bootloader-Wechsel ändern. Das Terminal wird mit `Ctrl-C` beendet.

## Erwartetes Verhalten ohne externe Reader-Hardware

| NFC-Gerät | Verhalten am unveränderten M1 |
|---|---|
| gewöhnlicher NFC-Tag | keine Erkennung |
| Smartphone | keine Erkennung |
| kontaktlose Bankkarte | keine Erkennung |
| Firmen-/PKI-Karte | keine Erkennung |
| YubiKey 5 NFC | keine Erkennung |

Es gibt weder UID, ATQA, SAK, ATS, NDEF noch Rohdaten, weil der M1 kein
Readerfeld erzeugen und keine Karte aktivieren kann.

## Geeignete externe Hardware

### Empfehlung für den ersten Prototyp: PN532-Breakout

Ein PN532-Modul mit 3,3-V-Logik ist für einen ersten YubiKey-Test praktikabel.
Der PN532 unterstützt NFC-A/-B, ISO/IEC 14443-4/ISO-DEP und den Austausch
beliebiger Datenframes. Damit sind UID, ATQA, SAK, ATS und anschließend APDUs
zu einem YubiKey grundsätzlich erreichbar.

Nachteile:

- älterer Reader-Chip
- übliche Arduino-Libraries decken nicht automatisch alle Protokolldetails ab
- kein ISO 15693/NFC-V
- billige Module unterscheiden sich bei Antenne, Pegeln und Schalterstellung

### Empfehlung für breitere Diagnostik: PN7160

Wenn auch NFC-A, NFC-B, NFC-F, NFC-V/ISO 15693, ISO-DEP und sauberes
Multi-Technologie-Polling wichtig sind, ist ein PN7160-NCI-Modul die bessere
Langzeitlösung. Der Softwareaufwand und Ressourcenbedarf sind allerdings höher
als beim PN532.

## Elektrische Anbindung

Eine mögliche I2C-Anbindung eines externen Frontends wäre:

| Reader | ThinkNode M1 |
|---|---|
| VCC | 3,3 V, Belastbarkeit des M1-Reglers vorher prüfen |
| GND | GND |
| SDA | P0.26 (`PIN_WIRE_SDA`) |
| SCL | P0.27 (`PIN_WIRE_SCL`) |
| IRQ | zusätzlicher freier GPIO |
| VEN/RST | zusätzlicher freier GPIO |

Das M1-Datenblatt führt P0.26/P0.27 und freie GPIOs nicht an einem externen
Steckverbinder heraus. Vor einem Umbau muss deshalb anhand eines vollständigen
Schaltplans, von Testpads oder durch Durchgangsmessung geklärt werden, ob diese
Signale zugänglich sind. SWDIO/SWCLK sollten nicht als Reader-GPIO missbraucht
werden. Ebenso sollten keine belegten LoRa-, Display-, GPS- oder QSPI-Pins ohne
neue Hardwareprüfung umgewidmet werden.

Wenn die 3,3-V-Stromreserve des M1 unbekannt ist, sollte das Reader-Modul aus
einem eigenen geregelten 3,3-V-Versorgungszweig gespeist werden. Die Massen
müssen verbunden sein. 5-V-Pegel dürfen nicht direkt an den nRF52840 gelangen.

## Softwareanbindung mit externem Reader

Für einen PN532-Prototyp wäre der nächste sinnvolle Aufbau:

1. separaten `NfcDiagnostics`-Helper anlegen,
2. Code vollständig mit `ENABLE_NFC_DIAGNOSTICS` kapseln,
3. PN532 über I2C oder SPI initialisieren,
4. ausschließlich Polling und lesende Kommandos verwenden,
5. ISO14443-A-Aktivierung und RATS/ATS protokollieren,
6. NDEF nur bei bekannten Tagtypen lesen,
7. APDU-Kommunikation getrennt und mit fester Allowlist implementieren,
8. keine UIDs oder Kartendaten persistent speichern.

Beim PN7160 würde statt einer einfachen PN532-Arduino-Library ein NCI-Stack
benötigt. Dafür wäre die Protokollerkennung vollständiger und robuster.

## Erwartete Diagnosen mit externem Reader

| Gerät | Typisches Ergebnis |
|---|---|
| NFC-Type-2-Tag | NFC-A, UID, ATQA, SAK; häufig NDEF lesbar; keine ATS |
| Smartphone | nur erkennbar, wenn Card Emulation oder ein passender NFC-Modus aktiv ist |
| Bankkarte | NFC-A oder NFC-B, meist ISO-DEP und ATS; keine Zahlungsdaten auslesen |
| Firmen-/PKI-Karte | je nach Karte NFC-A/-B und ISO-DEP; Anwendungen sind kartenspezifisch |
| YubiKey 5 NFC | NFC-A, ISO-DEP, ATS; APDU-Austausch prinzipiell möglich |

UID, ATQA, SAK und ATS sind keine sichere Identität und dürfen nicht als alleinige
Freischaltentscheidung verwendet werden. Viele Werte sind kopierbar, zufällig
oder geräte-/sitzungsabhängig.

## YubiKey-Einschätzung

Mit dem unveränderten ThinkNode M1 ist ISO-DEP/APDU-Kommunikation nicht
realistisch. Mit einem korrekt angebundenen PN532 oder PN7160 ist sie technisch
realistisch.

Für eine spätere sichere Freischaltung sollte nicht die UID geprüft werden.
Stattdessen sollte der M1 eine zufällige Challenge erzeugen und eine passende
YubiKey-Anwendung eine kryptographisch prüfbare Antwort liefern. Auswahl und
Sicherheitsmodell dieser Anwendung - zum Beispiel PIV, OpenPGP oder eine
geeignete FIDO-/OATH-Lösung - sind ein eigener Schritt. Schreibende oder
konfigurationsändernde APDUs bleiben dabei ausgeschlossen.

## Quellen

- Elecrow ThinkNode M1 Produktseite:
  <https://www.elecrow.com/thinknode-m1-meshtastic-lora-signal-transceiver-powered-by-nrf52840-with-154-screen-support-gps.html>
- Elecrow ThinkNode M1 DataSheet V1.0:
  <https://www.elecrow.com/download/product/CIL12901M/ThinkNode%20M1_LoRa_Meshtastic_Transceiver_DataSheet.pdf>
- Nordic nRF52840 Produktseite:
  <https://www.nordicsemi.com/Products/nRF52840>
- NXP PN532:
  <https://www.nxp.com/products/rfid-nfc/nfc-hf/nfc-readers/nfc-controller-with-integrated-firmware:PN532_C1>
- NXP PN7160:
  <https://www.nxp.com/products/rfid-nfc/nfc-hf/nfc-readers/plug-and-play-nfc-controller-with-integrated-firmware-and-nci-interface:PN7160>
