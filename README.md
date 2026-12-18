# sprk_fw

One repo, two microcontrollers:

| Folder | Chip | Toolchain | Job |
|---|---|---|---|
| `core/` | ESP32-S3-N16R8 | ESP-IDF | Port manager, protocols, Wi-Fi, high-level logic |
| `limbs/` | RP2350B (or RP2040) | Pico SDK | PWM and encoder counting for the drive |
| `shared/` | both | plain C headers | Definitions both sides must agree on (Core <-> Limbs link) |

## First-time setup

1. **Install VS Code and Git.**
   On Linux, also install the ESP-IDF prerequisites and add yourself to the `dialout` group:
   ```
   sudo apt install git wget flex bison gperf python3 python3-pip python3-venv cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0
   sudo usermod -aG dialout $USER   # then log out and back in
   ```
2. **Clone the repo and open `sprk_fw.code-workspace`** (File > Open Workspace from File...).
   Don't open the folder itself. When VS Code offers the recommended extensions, install them
   (or Extensions view > filter `@recommended`). The Pico extension also installs Cortex-Debug,
   MicroPico and Python. That's expected.
3. **Keep your machine settings out of the repo.** Command Palette (Ctrl+Shift+P) >
   `ESP-IDF: Select where to Save Configuration Settings` > **User settings**.
   Your ESP-IDF install path and serial port then go into your own VS Code settings instead of
   `core/.vscode/settings.json`.
4. **Install ESP-IDF.** `ESP-IDF: Open ESP-IDF Installation Manager`, then install
   **ESP-IDF `vX.Y.Z`** (fill in the exact version the project uses). Then:
   - `ESP-IDF: Pick a Workspace Folder` > **Core (ESP32-S3)**
   - `ESP-IDF: Select Current ESP-IDF Version`
   - `ESP-IDF: Doctor Command`. Everything should come back found.
5. **Pico toolchain.** Open any file under Limbs. The Raspberry Pi Pico extension reads the SDK and
   toolchain versions from `limbs/CMakeLists.txt` and downloads them into `~/.pico-sdk` if they're
   missing.
6. **Build.**
   - Core: with Core picked, `ESP-IDF: Build, Flash and Start a Monitor on your Device`
     (the flame icon in the status bar). The serial port is auto-detected; if you have several boards
     plugged in, use `ESP-IDF: Select Port to Use`.
   - Limbs: Raspberry Pi Pico sidebar > **Compile Project** / **Run Project**.
   - Debugging: in Run and Debug, pick the configuration with the right folder name in brackets.

## Rules for committing

- **No personal paths or ports in `*/.vscode/*.json`.** Run `git diff` on those files before every commit.
  If you see your username, a `COM`/`tty` port, or an `idf.currentSetup` line, move it to your User settings.
- **Changed menuconfig?** Run `ESP-IDF: Save Default SDKCONFIG file (save-defconfig)`, then commit both
  `core/sdkconfig` and `core/sdkconfig.defaults`.
- **Don't reorder the folders** in `sprk_fw.code-workspace`. The Pico extension only sees the first one,
  so Limbs has to stay first.
- **No dev containers.** Both extensions install their own toolchains, and flashing from Docker
  needs USB passthrough, which most setups don't have.

## Shared code

Put cross-chip definitions in `shared/include/sprk/` and include them as `#include "sprk/link.h"`.
`shared/CMakeLists.txt` works for both builds. The hookup lines in each project:

- `core/CMakeLists.txt`, **above** `include($ENV{IDF_PATH}/tools/cmake/project.cmake)`:
  ```cmake
  set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../shared")
  ```
- `core/main/CMakeLists.txt`, add to `idf_component_register(...)`:
  ```cmake
  REQUIRES shared
  ```
  Once `main` lists any `REQUIRES`, it no longer gets every component automatically. Add each
  driver to that list as you start using it (e.g. `esp_driver_gpio`, `esp_driver_spi`,
  `esp_driver_i2c`, `esp_driver_uart`, `esp_adc`).
- `limbs/CMakeLists.txt`, at the bottom (leave the extension's "DO NOT EDIT" block at the top alone):
  ```cmake
  add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../shared ${CMAKE_BINARY_DIR}/shared)
  target_link_libraries(limbs sprk_shared)
  ```
