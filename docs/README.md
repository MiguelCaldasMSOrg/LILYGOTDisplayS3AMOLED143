# Documents

Hardware documents for the LILYGO T-Display S3 AMOLED 1.43. [hardware.md](hardware.md) is this project's own summary of the pin map, on-board parts and caveats, checked against the schematic.

Third-party documents, models and images belong to their publishers. They are **not** covered by [The Unlicense](../LICENSE) of this project.

Files marked **local only** are not committed because their terms do not allow redistribution. Download them into place with:

```powershell
powershell -ExecutionPolicy Bypass -File tools\fetch-vendor-files.ps1
```

`<LILYGO>` below stands for `https://github.com/Xinyuan-LilyGO/T-Display-S3-AMOLED-1.43-1.75/blob/87aabe888eea6a7c0f95ce1991ca75fa98c2a172`.

## Board

| Document | Covers | Source | Version and date | Terms |
|---|---|---|---|---|
| [Schematic](schematic/T-Display-S3-AMOLED-1.43-1.75_V1.0.pdf) | Complete circuit of the 1.43" and 1.75" boards, 2 pages | `<LILYGO>/project/` | V1.0, 2024-05-29 | MIT, [notice](schematic/LICENSE-LILYGO.txt) |
| [PCB 3D model](mechanical/3D_PCB_T-Display-S3-AMOLED-1.43-1.75_V1.0_202504081815.step) | Board outline and component placement (STEP) | `<LILYGO>/structure/` | V1.0, 2025-04-08 | MIT, [notice](lilygo/LICENSE-LILYGO.txt) |
| [Enclosure parts](mechanical/) | `Bracket.stl`, `Complete Set.stl`, `Transparent Shell.stl`, `H741-1.stp`; the publisher does not state which board size they fit | `<LILYGO>/structure/` | Undated | MIT, [notice](lilygo/LICENSE-LILYGO.txt) |
| [LILYGO repository README](lilygo/README.md) | Vendor pin tables, part list, library versions, sleep current measurements, FAQ | `<LILYGO>/README.md` | Commit `87aabe8` | MIT, [notice](lilygo/LICENSE-LILYGO.txt) |
| `vendor/wiki/index.md`, `quick-start.md`, 4 images (local only) | Product page: features, dimensions (28 × 42mm), connector labels, setup | [Device wiki](https://wiki.lilygo.cc/products/t-display-series/t-display-s3-amoled-1.43), from [Xinyuan-LilyGO/documentation](https://github.com/Xinyuan-LilyGO/documentation) `819a97f` | Commit `819a97f` | No license published |

Some links inside the copied vendor README point to files that live in other folders here or only in the LILYGO repository.

## Components

All of these are **local only**, under `vendor/datasheets/`.

| File | Part and role | Source | Version and date | Terms |
|---|---|---|---|---|
| `ESP32-S3_datasheet.pdf` | ESP32-S3R8 microcontroller | [Espressif](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf) | v2.2 | © Espressif, all rights reserved |
| `W25Q128JV_flash.pdf` | 16MB QSPI flash | [Winbond](https://www.winbond.com/resource-files/W25Q128JV%20RevI%2008232021%20Plus.pdf) | Rev. I, 2021-08-23 | © Winbond, all rights reserved |
| `SH8601Z_display_controller.pdf` | SH8601 AMOLED controller | `<LILYGO>/information/SH8601Z.pdf` | Preliminary 0.0, 2021 | Shenghe Micro, confidential |
| `CO5300_display_controller.pdf` | CO5300 AMOLED controller | `<LILYGO>/information/CO5300_V0.01.pdf` | V0.01, 2023-07-24 | © Chipone |
| `DO0143FMST10_panel.pdf` | 1.43" 466 × 466 round AMOLED module, including its dimension drawing | `<LILYGO>/information/DO0143FMST10-DWO.pdf` | Rev. 0.0, 2025-01-13 | © DWO product specification |
| `FT3168_touch.pdf` | Capacitive touch controller | `<LILYGO>/information/FT3168.pdf` | Version 1.0 | FocalTech, proprietary and confidential |
| `PCF8563_rtc_NXP.pdf` | Real-time clock, register reference | `<LILYGO>/information/PCF8563.pdf` | Rev. 10, 2012-04-03 | © NXP, all rights reserved |
| `PCF8563_rtc_board_part.pdf` | PCF8563 as sourced for the board (Chinese) | `<LILYGO>/information/` | Undated, PDF from 2020 | Chip vendor document |
| `SY6970_charger.pdf` | Charger, power path and OTG boost, register reference | `<LILYGO>/information/AN_SY6970.pdf` | Rev. 0.1, 2019 | Silergy, confidential |
| `SY6970_evaluation_board.pdf` | SY6970 reference circuit | `<LILYGO>/information/EVB_SY6970.pdf` | Rev. 0.0, 2019 | Silergy, confidential |
| `SY8089_regulator.pdf` | 3.3V step-down regulator | [LCSC](https://datasheet.lcsc.com/datasheet/pdf/400ca014d7a690f5be0127468f87fcc6.pdf) | Rev. 0.9A | Silergy, confidential |

## Code

Manufacturer example code is under [examples/untested](../examples/untested/README.md).

## Not available

- A 2D dimension drawing of the circuit board: LILYGO publishes only the 3D model.
- Datasheets for connectors and passive parts (USB-C receptacle, microSD socket, Qwiic connector, battery connector, buttons, crystals, ESD protection, inductors, diodes) and for the RTC backup cell: LILYGO does not publish them.
- The ESP32-S3 technical reference manual is not copied here; Espressif publishes it [online](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf).
- Documents that apply only to the 1.75" board (H0175Y003AM panel) are not collected.
