# History

- 2026-12-29: Add board setup, touch-based Wi-Fi configuration, and project documentation.
- 2026-12-29: Add the schematic, 3D models, hardware notes, a document index and LILYGO's example code.
- 2026-12-29: Split the sketch into modules with screens and serial commands for every on-board device, rebuild Wi-Fi setup on LVGL for the round panel, and save credentials only after the chosen network has connected.
- 2026-12-29: Run on an SH8601 board: enlarge the touch areas near the screen edges, read the touch chip ID once the controller answers, restore USB serial after light sleep, add the `system` command and join diagnostics, and correct the `sd list` and `battery` output.
- 2026-12-29: Correct touch positions from on-screen calibration, handle readings at the rim, and mark each tap on the Touch test page.
