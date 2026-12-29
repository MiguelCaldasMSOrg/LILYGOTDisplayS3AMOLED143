# Hardware notes

Summary of the board as drawn in the [V1.0 schematic](schematic/T-Display-S3-AMOLED-1.43-1.75_V1.0.pdf). Nothing here has been measured on a physical board.

## Parts

| Part | Role | Connection |
|---|---|---|
| ESP32-S3R8 | Microcontroller, 2.4GHz Wi-Fi, Bluetooth LE, 8MB octal PSRAM | |
| W25Q128 | 16MB flash | Flash bus |
| SY8089 | 3.3V regulator | |
| SH8601 or CO5300 | 466 × 466 round AMOLED, 1.43" | QSPI |
| FT3168 | Capacitive touch | I2C `0x38` |
| PCF8563 | Real-time clock with rechargeable backup cell | I2C `0x51` |
| SY6970 | Li-ion charger, power path, 5V boost | I2C `0x6A` |

## Pin map

| GPIO | Signal | Notes |
|---|---|---|
| 0 | BOOT button | 10K pull-up; strapping pin |
| 4 | Battery voltage | Half the battery voltage (100K/100K divider) |
| 6 | I2C SCL | Shared by touch, RTC and charger |
| 7 | I2C SDA | Shared by touch, RTC and charger |
| 9 | Touch and RTC interrupts | See below |
| 10 | Display CS | |
| 11, 13, 14, 15 | Display data 0 to 3 | |
| 12 | Display clock | |
| 16 | Display power enable | 10K pull-down; drive high |
| 17 | Display reset | |
| 19, 20 | USB D-, D+ | USB-C wired as a device |
| 38, 39, 40, 41 | microSD CS, MOSI, MISO, SCLK | No card-detect signal |
| 43, 44 | UART0 TX, RX and the Qwiic connector | 10K pull-ups |

The `RESET` button pulls `CHIP_PU` and cannot be read by software.

## Connectors

**Qwiic/STEMMA QT**, pins 1 to 4: GND, 3V3, GPIO43 (SDA), GPIO44 (SCL). The ROM boot messages toggle GPIO43.

**H1**, pins 1 to 14: GPIO46, SD MOSI, GPIO45, SD CS, U0RXD, 3V3, U0TXD, GND, GPIO42, GND, SD SCLK, BAT, SD MISO, BAT.

**H2**, pins 1 to 14: SCL, GPIO1, SDA, GPIO2, GPIO18, GPIO3, GND, GPIO5, GND, GPIO47, VBUS, GPIO48, VBUS, GPIO21.

GPIO 1, 2, 3, 5, 18, 21, 42, 45, 46, 47 and 48 are otherwise unused. GPIO 3, 45 and 46 are strapping pins.

## Caveats

- **Power without a battery.** LILYGO warns that the SY6970 output is unstable when the board is powered from 5V with no battery, and that firmware should then disconnect the battery switch (`BATFET_DIS`). Doing that while running from the battery switches the board off.
- **Interrupt line.** The schematic draws diodes D8 (touch) and D0 (RTC) with their anodes at the interrupt sources and cathodes at GPIO9. As drawn, neither source can pull GPIO9 low. Vendor examples use GPIO9 as an interrupt anyway; verify on hardware before relying on it, especially for wake-up.
- **Touch reset.** The FT3168 reset line is an RC circuit with no GPIO, so firmware cannot recover the controller from hibernation without a power cycle.
- **Charger signals.** The SY6970 interrupt, status, D+, D- and power-on pins are not connected, so charger state is read over I2C only. The OTG pin is pulled high; the boost converter is controlled by the `OTG_CONFIG` register bit.
- **Display variant.** Boards may carry an SH8601 or a CO5300 controller. The CO5300 panel needs a column offset of 6. Reading register `0xDA` over QSPI returns `0x86` on an SH8601 panel; Waveshare's code for the same controllers treats `0xFF` as CO5300.
- **Display clock.** The SH8601 datasheet allows QSPI writes up to 50MHz. LILYGO's examples use 80MHz; the firmware uses 40MHz after one board showed stray pixels at 80MHz.
- **Touch start-up.** After the display power is switched on, the FT3168 ID register `0xA0` reads `0` for a moment before it reads `0x03`.
- **Touch coordinates.** The FT3168 reports `1` to `466` on each axis, limited to a circle of radius 233 around `233, 233`. On one SH8601 board it reported positions about 1.19 times further from the centre than the finger, so the firmware scales them back, and a finger further out than about 196 pixels reads as 196.
- **USB serial output.** With the port closed on the computer, ESP32 core 3.3.12 by default makes each print wait about 2s once its 256-byte buffer is full. The firmware enlarges the buffer and shortens the timeout, which limits the wait to about 40ms.
- **USB serial and sleep.** Light and deep sleep disconnect the USB serial port. The sketch re-enumerates it after light sleep, and Windows can reset the board when it first opens a re-enumerated port.
- **Vendor SD pin table.** The LILYGO README lists SD CS as IO4. The schematic and vendor `pin_config.h` show IO38; IO4 is the battery voltage input.
- **Vendor `pin_config.h`.** The copy used by the examples selects the 1.75" panel (`H0175Y003AM`) by default. Select a `DO0143...` definition for this board.
