# LILYGO T-Display S3 AMOLED 1.43

Arduino sketch for the [LILYGO T-Display S3 AMOLED 1.43](https://wiki.lilygo.cc/products/t-display-series/t-display-s3-amoled-1.43), an ESP32-S3 board with a 466×466 AMOLED display, capacitive touch, battery management, RTC, microSD slot, and Qwiic/STEMMA QT connector.

## Wi-Fi setup

The display lists nearby 2.4GHz networks. Tap a network, enter its password using the on-screen keyboard, and tap **Join**. Use **Page** to cycle between lowercase, uppercase, numbers, and symbols. Open networks connect without a password. After a successful connection the sketch saves the network and password in ESP32 nonvolatile storage and reconnects at startup. Failed connection attempts do not replace saved credentials. Tap **Networks** to choose another network.

The keyboard accepts printable ASCII passwords; hidden networks and enterprise authentication are not supported. Credentials are stored in plaintext unless flash encryption is enabled separately. The sketch does not configure flash encryption.

## Board support

The sketch initializes the display, touch I2C bus, and microSD SPI bus, probes the RTC and power-management controller, and reports their presence and battery ADC measurement on USB serial. The RTC and power-management controller are not configured; Bluetooth, USB OTG, and expansion peripherals are available through the ESP32 Arduino core but are not configured by the sketch.

The board may use an SH8601 or CO5300 display controller. SH8601 is selected by default; change `DISPLAY_CO5300` to `1` at the top of the sketch for a CO5300 panel.

**Power:** LILYGO warns that the SY6970 output can be unstable when powered from 5V without a battery. Connect a battery or disable its battery channel using appropriate power-management software before operating that way. This sketch does not change the battery channel.

## Build and upload

Install the Espressif ESP32 Arduino core and **GFX Library for Arduino** (tested for compilation with ESP32 core 3.3.12 and GFX 1.7.0). Open `firmware\BoardSetup\BoardSetup.ino` in Arduino IDE and select **ESP32S3 Dev Module**, 16MB flash, OPI PSRAM, QIO flash mode, Hardware CDC and JTAG, and USB CDC on boot. Select the board's serial port and upload.

With Arduino CLI:

```powershell
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB" firmware\BoardSetup
arduino-cli upload -p COMx --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB" firmware\BoardSetup
```

Replace `COMx` with the device port. The sketch has not been verified on physical hardware.

## Reference material

- [Device wiki page](https://wiki.lilygo.cc/products/t-display-series/t-display-s3-amoled-1.43)
- [Hardware notes](docs/hardware.md): pin map, connectors and caveats
- [Documents](docs/README.md): schematic, 3D models and datasheets, with sources and terms
- [Manufacturer examples](examples/untested/README.md), untested

## License

This project is released under [The Unlicense](LICENSE). Dependencies, the third-party documents, models and images in `docs`, and the code in `examples` are not covered by it; they keep their own terms.
