# LILYGO T-Display S3 AMOLED 1.43

Arduino sketch for the [LILYGO T-Display S3 AMOLED 1.43](https://wiki.lilygo.cc/products/t-display-series/t-display-s3-amoled-1.43), an ESP32-S3 board with a 466×466 AMOLED display, capacitive touch, battery management, RTC, microSD slot, and Qwiic/STEMMA QT connector.

## Wi-Fi setup

At start-up the board joins the saved network, or lists the 2.4GHz networks in range, strongest first, with signal strength and a lock on protected ones. Tap a network, type its password and tap **Join**. The keyboard shows groups of characters; tapping a group opens large keys, lowercase and uppercase for letters. The eye button shows or hides the password.

A network and its password are saved only after that network has connected and given the board an address. A failed attempt says why and leaves the saved network as it was. **Forget** erases the saved network. Passwords of 8 to 63 printable ASCII characters are accepted; hidden, enterprise (802.1X) and WEP networks are not supported. The password is stored in plaintext unless flash encryption is enabled separately, which the sketch does not do.

## Devices

The **Device** button opens a page for each part of the board, and the serial port (115200 baud) takes commands for all of them; send `help` for the list.

| Part | Screen | Serial commands |
|---|---|---|
| AMOLED display | Brightness; dims after 1 minute idle, off after 5 minutes | `brightness` |
| Touch | Touch test: position, gesture and a dot where the touch landed | `touch`, `i2c` |
| Real-time clock | Time with UTC offset, network sync, alarm | `rtc`: read, set, sync, alarm, timer |
| Charger and battery | Voltages, charge state, charging on or off, battery fitted, 5V output, power off | `pmu`, `battery` |
| microSD and flash storage | Mount, read/write test, format flash | `sd`, `flash` |
| Bluetooth LE | Battery service, scan for devices | `ble` |
| USB | Mode and host state; keyboard test in USB-OTG mode | `usb` |
| Qwiic connector and headers | Qwiic I2C scan, free GPIO list | `qwiic`, `gpio` |
| Sleep and system | Light and deep sleep, restart, memory, uptime | `sleep`, `system`, `restart` |
| BOOT button | Short press: screen on or off. Long press: Device menu | `button` |

The clock is set from network time after each connection. The RESET button restarts the board.

**Touch calibration:** `firmware\BoardSetup\board_config.h` holds a correction measured on one board, whose controller reports positions about 1.19 times further from the centre than the finger. If taps miss on another board, compare the `touch` command's controller values with where the finger is and adjust it. At the very edge, taps can register a few millimetres inward.

**Running without a battery:** LILYGO warns that the SY6970 output is unstable when the board is powered from 5V with no battery. Set **Battery: no** on the Power page (or `pmu fitted no`) before relying on that; the sketch then disconnects the battery switch and charging whenever USB power is present. The setting is saved.

## Build and upload

Install:

- Espressif ESP32 Arduino core 3.3.12
- GFX Library for Arduino 1.7.0
- lvgl 9.3.0

LVGL is configured by `firmware\BoardSetup\build_opt.h`; no `lv_conf.h` is needed. The display controller is SH8601 by default; for a CO5300 panel set `DISPLAY_CO5300` to `1` in `firmware\BoardSetup\board_display.h`.

In Arduino IDE open `firmware\BoardSetup\BoardSetup.ino`, select **ESP32S3 Dev Module** with 16MB flash, OPI PSRAM, the **16M Flash (3MB APP/9.9MB FATFS)** partition scheme, USB CDC on boot and USB mode **Hardware CDC and JTAG**, then upload. USB mode **USB-OTG (TinyUSB)** enables the USB keyboard test.

With Arduino CLI:

```powershell
$fqbn = "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn $fqbn firmware\BoardSetup
arduino-cli upload -p COMx --fqbn $fqbn firmware\BoardSetup
```

Replace `COMx` with the device port. For USB-OTG use `USBMode=default`; for a CO5300 panel without editing the header add `--build-property "compiler.cpp.extra_flags=-DDISPLAY_CO5300=1"`.

## Tested state

The sketch builds for both display controllers and both USB modes. On a board with an SH8601 panel, in Hardware CDC and JTAG mode and powered from USB without a battery, these work: the touch screen and its buttons, joining and saving a network, rejoining it at start-up, rejecting a wrong password, Bluetooth scanning, flash storage, RTC alarm and timer, charger readings, timed light and deep sleep, and the I2C devices.

Not verified: the CO5300 panel, the USB keyboard, battery power and charging, a microSD card, the Qwiic connector and GPIO headers, the BOOT button and dimming.

## Reference material

- [Device wiki page](https://wiki.lilygo.cc/products/t-display-series/t-display-s3-amoled-1.43)
- [Hardware notes](docs/hardware.md): pin map, connectors and caveats
- [Documents](docs/README.md): schematic, 3D models and datasheets, with sources and terms
- [Manufacturer examples](examples/untested/README.md), untested

## License

This project is released under [The Unlicense](LICENSE). Dependencies, the third-party documents, models and images in `docs`, and the code in `examples` are not covered by it; they keep their own terms.
