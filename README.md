# sprk_fw

One repo, two microcontrollers:

| Folder | Chip | Toolchain | Job |
|---|---|---|---|
| `core/` | ESP32-S3-N16R8 | ESP-IDF 6.1.1 | Port manager, protocols, Wi-Fi, high-level logic |
| `limbs/` | RP2040 (Raspberry Pi Pico) | Pico SDK 2.3.1 | PWM and encoder counting for the drive |
| `shared/` | both | plain C headers | Definitions both sides must agree on (Core <-> Limbs link) |

> Limbs might move to an RP2350B later. That's a possible upgrade, not a plan. For now everything targets
> the RP2040 Pico (`PICO_BOARD pico` in `limbs/CMakeLists.txt`). The VS Code folder is labeled as
> "Limbs (RP2350)"; I am too lazy to change it for now.

## What you need

- **Windows 10 or 11.** macOS and Linux aren't supported yet; see [Not supported: macOS / Linux](#not-supported-macos--linux).
- [VS Code](https://code.visualstudio.com/) and [Git](https://git-scm.com/).
- An ESP32-S3-N16R8 dev board and a Raspberry Pi Pico (RP2040).
- USB **data** cables. Many cheap cables only charge, and the board never shows up.
- Optional, for stepping through Limbs code: a Raspberry Pi Debug Probe.

## One-time setup

1. **Clone the repo.**
   ```
   git clone https://github.com/Cr1spyPancake/SPRK-Firmware.git
   ```
2. **Open `sprk_fw-core.code-workspace`** with File > Open Workspace from File... Don't open the folder
   itself. When VS Code offers the recommended extensions, install them (or Extensions view > filter
   `@recommended`):
   - ESP-IDF (`espressif.esp-idf-extension`)
   - C/C++ (`ms-vscode.cpptools`)
   - Raspberry Pi Pico (`raspberry-pi.raspberry-pi-pico`). It also installs Cortex-Debug, MicroPico
     and Python as dependencies.

   **Don't install CMake Tools or the C/C++ Extension Pack** (the pack includes CMake Tools). The C/C++ extension is fine, but not the pack. It fights
   both chip extensions over the build. If you already have it, disable it for this workspace
   (Extensions view > CMake Tools > Disable (Workspace)).
3. **Keep your machine settings out of the repo.** Command Palette (Ctrl+Shift+P, or F1) >
   `ESP-IDF: Select Where to Save Configuration Settings` > **Global (User settings)**.
   If you choose *Workspace*, the extension writes your ESP-IDF install path into the
   `.code-workspace` file, which is committed.
4. **Install ESP-IDF 6.1.1. (~3GB)**
   - `ESP-IDF: Open ESP-IDF Installation Manager` > install **v6.1.1**.
   - `ESP-IDF: Select Current ESP-IDF Version` > 6.1.1.
   - `ESP-IDF: Doctor Command`. Everything should come back found.
5. **Install the Pico toolchain.** Open the pico workspace: `sprk_fw-limbs.code-workspace`. The Raspberry Pi Pico extension
   reads the versions from `limbs/CMakeLists.txt` and downloads the SDK, compiler, picotool, CMake and
   Ninja into `%USERPROFILE%\.pico-sdk`. Watch the progress popup in the bottom right and wait for it
   to finish.
6. **Install the RP2040 USB driver (once).** `Run Pico Project (USB)` talks to the Pico through picotool,
   which needs the WinUSB driver on Windows:
   1. Hold the Pico's **BOOTSEL** button while plugging it in. It shows up as a drive called `RPI-RP2`.
   2. Run [Zadig](https://zadig.akeo.ie/), tick Options > List All Devices, select
      **RP2 Boot (Interface 1)**, choose **WinUSB** and click Install Driver.

   If you skip this, you can still flash by dragging the `.uf2` file onto the drive (see below).

## Which workspace to open

| Working on | Open | Builds and flashes |
|---|---|---|
| Core (ESP32-S3) | `sprk_fw-core.code-workspace` | Core only |
| Limbs (Pico) | `sprk_fw-limbs.code-workspace` | Limbs only |

Both windows show every folder, so you can read and edit all the code from either one. The ESP-IDF and
Pico extensions each misbehave when the other's project is active, so each workspace switches on only
one of them. You can have both windows open at the same time.

## Core: build and flash

1. Plug the ESP32-S3 board in through its **UART** port (often labelled `COM` or `UART`).
2. Click the flame icon in the status bar, or run `ESP-IDF: Build, Flash and Start a Monitor on Your Device`.
   - The serial port is found automatically. With several boards plugged in, pick one with
     `ESP-IDF: Select Port to Use`.
   - **Ctrl+]** closes the serial monitor.
3. To change project options, run `ESP-IDF: SDK Configuration Editor (Menuconfig)`. When you're done,
   see [Committing](#committing).

## Limbs: build and flash

1. Hold **BOOTSEL** while plugging in the Pico. You have to do this every time, because USB serial is
   turned off in `limbs/CMakeLists.txt`, so the extension can't reboot the Pico into BOOTSEL by itself.
2. In the Raspberry Pi Pico sidebar, click **Compile Project**, then **Run Project (USB)**.

Without the Zadig driver, compile as above, then drag `limbs/build/limbs.uf2` onto the `RPI-RP2` drive.
The Pico reboots and runs it.

## Debugging

- **Core.** The ESP32-S3 has a built-in USB-JTAG debugger, so no extra hardware is needed.
  1. Plug the board in through its **USB** port (the other one, not UART). The workspace already points
     OpenOCD at `board/esp32s3-builtin.cfg`.
  2. Run and Debug (Ctrl+Shift+D) > **Eclipse CDT GDB Adapter (Core (ESP32-S3))** > F5.
  3. If it complains that OpenOCD isn't running, start it with `ESP-IDF: OpenOCD Manager`.
- **Limbs.** This needs a Raspberry Pi Debug Probe.
  1. Connect the probe's `D` port to the Pico's 3-pin debug header (SWCLK, GND, SWDIO), and power the
     Pico over its own USB.
  2. Run and Debug > **Pico Debug (Cortex-Debug) (Limbs (RP2350))** > F5. The configuration works for the
     RP2040 too; the label is just the folder name.
  3. With the probe connected, `Flash Pico Project (SWD)` also flashes without BOOTSEL.

## Shared code

Put cross-chip definitions in `shared/include/sprk/` and include them as `#include "sprk/link.h"`.
Both builds already pick up `shared/`. One `shared/CMakeLists.txt` serves both:

- Core: `core/CMakeLists.txt` adds it with `EXTRA_COMPONENT_DIRS`, and `core/main/CMakeLists.txt` lists
  `REQUIRES shared`. Because `main` lists `REQUIRES`, it no longer gets every ESP-IDF component
  automatically. Add each driver there when you start using it (for example `esp_driver_gpio`,
  `esp_driver_spi`, `esp_driver_i2c`, `esp_driver_uart`, `esp_adc`).
- Limbs: the bottom of `limbs/CMakeLists.txt` runs `add_subdirectory(../shared)` and links `sprk_shared`.

If you change anything in `shared/`, build **both** Core and Limbs before pushing.

## Committing

Everyone pushes straight to `main`, so keep each push small and working.

```
git pull                  # before you start
# ...make your changes, build, test...
git add <files>
git commit -m "Short description of what changed"
git pull --rebase         # pick up anyone else's work
git push
```

Rules:

- **No personal paths or ports in committed settings.** Before committing, run `git diff` on
  `*/.vscode/*.json` and `*.code-workspace`. If you see your username, a drive path, a `COM` port or
  an `idf.currentSetup` line, undo that change and put the setting in your User settings instead.
  (`core/.vscode/settings.json` is gitignored because the ESP-IDF extension writes per-person paths there.)
- **Changed menuconfig?** Run `ESP-IDF: Save Default SDKCONFIG File (save-defconfig)`, then commit both
  `core/sdkconfig` and `core/sdkconfig.defaults`.
- **Don't reorder the folders** in the `.code-workspace` files. ESP-IDF starts on the first folder, so
  Core comes first in `sprk_fw-core`. The Pico extension only looks at the first folder, so Limbs comes
  first in `sprk_fw-limbs`.
- **Leave the "DO NOT EDIT" block** at the top of `limbs/CMakeLists.txt` alone. The versions in it decide
  what everyone's Pico extension downloads.
- **The Pico extension sometimes rewrites `limbs/.vscode/*`.** Check those diffs, and only commit changes
  you meant to make.
- **No dev containers.** Both extensions install their own toolchains, and flashing from Docker needs
  USB passthrough, which most setups don't have.

## Not supported: macOS / Linux

Most of the setup is already cross-platform. The CMake files find your home folder through
`USERPROFILE`/`HOME`, Core uses `IDF_PATH`, and `limbs/.vscode/settings.json` and `tasks.json` have
per-OS entries. These are the parts that break on macOS and Linux:

| File | Problem | Effect |
|---|---|---|
| `limbs/.vscode/c_cpp_properties.json` | `compilerPath` ends in `arm-none-eabi-gcc.exe` | IntelliSense can't find the compiler, so you get red squiggles in Limbs code |
| `limbs/.vscode/launch.json` | `serverpath` is `openocd.exe` in both configurations | Limbs debugging won't start |

Linux also needs:

- the ESP-IDF prerequisites:
  ```
  sudo apt install git wget flex bison gperf python3 python3-pip python3-venv cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0
  ```
- serial port access: `sudo usermod -aG dialout $USER`, then log out and back in.
- picotool's udev rules (from the `udev/` folder in the picotool repo), so it can reach the Pico without root.

Building and flashing would probably work after those steps. They haven't been tested.

## Troubleshooting

- **No COM port for the ESP32-S3.** Install the USB-serial driver for the chip on your board (Silicon Labs
  CP210x or WCH CH34x), and try another cable.
- **ESP-IDF commands fail.** Run `ESP-IDF: Doctor Command` and fix whatever it reports missing.
- **The Pico doesn't show up as `RPI-RP2`.** Hold BOOTSEL *before* plugging it in, and check that the
  cable carries data.
- **`Run Project (USB)` can't find the Pico.** The Zadig driver isn't installed (setup step 6). Drag the
  `.uf2` onto the drive instead.
