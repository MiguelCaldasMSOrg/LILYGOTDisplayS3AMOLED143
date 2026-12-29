# Manufacturer examples (untested)

Example code published by LILYGO for the T-Display S3 AMOLED 1.43 and 1.75, copied unchanged from [Xinyuan-LilyGO/T-Display-S3-AMOLED-1.43-1.75](https://github.com/Xinyuan-LilyGO/T-Display-S3-AMOLED-1.43-1.75) at commit `87aabe888eea6a7c0f95ce1991ca75fa98c2a172`.

**None of these examples has been built or run for this project.** They are reference material, not part of this project's sketch.

## Licenses

This code is **not** covered by [The Unlicense](../../LICENSE) of this project.

- The LILYGO repository is MIT licensed: [LICENSE-LILYGO.txt](LICENSE-LILYGO.txt).
- Many source files carry their own `@License: GPL 3.0` header: [LICENSE-GPL-3.0.txt](LICENSE-GPL-3.0.txt). Keep those headers.
- `debug/TouchDrv_CST9217_GetPoint` is MIT, © lewis he, as stated in its header.
- The LVGL benchmark demo files and assets come from LVGL (MIT): [LICENSE-LVGL.txt](LICENSE-LVGL.txt).

## Before building

- Folders and main files are named so that Arduino IDE opens them. Each folder that needs `pin_config.h` has a copy of the vendor file, which selects the 1.75" panel (`H0175Y003AM`). Edit it to select `DO0143FAT01` (SH8601) or `DO0143FMST10` (CO5300) for the 1.43" board.
- LILYGO builds against the libraries in the `libraries` folder of its repository: Arduino_DriveBus 1.1.16, Arduino_GFX 1.3.7, JPEGDEC 1.2.8, lvgl 8.3.5 and SensorLib (2024-09-07). Newer versions may not compile.
- Image data headers and two sketches are not committed (see below). Download them with `powershell -ExecutionPolicy Bypass -File tools\fetch-vendor-files.ps1` from the repository root.

## Examples

| Folder | Libraries beyond the ESP32 core |
|---|---|
| `Battery_Measurement` | None |
| `Deep_Sleep_PCF8563_Timer_Wake_Up` | DriveBus |
| `Deep_Sleep_Wake_Up` | DriveBus, GFX |
| `Deep_Sleep_Wake_Up_H0175Y003AM` (1.75") | GFX, SensorLib |
| `Dragon_ball_radar` * | GFX, lvgl, SensorLib |
| `FT3168` | DriveBus |
| `GFX` | GFX |
| `GFX_FT3168_Image` * | DriveBus, GFX |
| `Light_Sleep_Wake_Up` | DriveBus, GFX |
| `Light_Sleep_Wake_Up_H0175Y003AM` (1.75") | DriveBus, GFX, SensorLib |
| `lvgl_benchmark` | DriveBus, GFX, lvgl, SensorLib |
| `Original_Test` (factory test) * | DriveBus, GFX, SensorLib |
| `PCF8563`, `PCF8563_Scheduled_INT`, `PCF8563_Timer_INT` | DriveBus |
| `SD` | None |
| `SY6970`, `SY6970_OTG` | DriveBus |
| `debug/ChipScan`, `debug/IIC_Scan_2`, `debug/IO` | None |
| `debug/gfx_christmas_tree_image` *, `debug/gfx_dragon_ball_image` * | GFX |
| `debug/GFX_CST9217_Image` * (1.75") | GFX, SensorLib |
| `debug/GFX_CST9217_Image_Lvgl_benchmark` * (1.75") | GFX, lvgl, SensorLib |
| `debug/GFX_PDQ` | GFX |
| `debug/High_Intensity_Test` * | DriveBus, GFX |
| `debug/Lvgl_LasVegas_Mega_Sphere_GIF` * | DriveBus, GFX, lvgl, SensorLib |
| `debug/SD_MJPEG`, `debug/SD_MJPEG_Loop` | GFX, JPEGDEC |
| `debug/TouchDrv_CST9217_GetPoint` (1.75") | SensorLib |
| `debug/Wifi_AP_Contract` | DriveBus |
| `esp-idf` (ESP-IDF project sources: `iic_scan`, `touch`, `screen_touch_lvgl_9` *) | cpp_bus_driver, lvgl 9, esp_lcd_touch_cst9217 |

\* Needs files downloaded by the script.

## Not committed

| Files | Reason |
|---|---|
| Image data headers and sources (`Material_16Bit_466x466px.h`, the Dragon Ball, Christmas tree, radar, Las Vegas and LVGL 9 images) | Artwork with no stated redistribution rights |
| `Original_Test`, `debug/High_Intensity_Test` | The sources hard-code Wi-Fi network names and passwords |

## Not copied

The vendor repository's bundled libraries, prebuilt firmware binaries, PlatformIO configuration and example media files (`.jpg`, `.png`, `.mjpeg`) stay in the LILYGO repository. So does `TouchDrv_CST9217_GetPoint.ino.cpp`, a generated preprocessor output that would break an Arduino build.
