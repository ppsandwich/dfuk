# DFUk

A browser installer and custom ESP-IDF firmware that turns a **Spark Analyzer plus a controlled source adapter** into a development Mac DFU key.

**Status:** real ESP32-C3 binaries are included and the software tests pass. No physical Spark Analyzer, source adapter or Mac has been tested with this release. The adapter is an interface specification, not a finished PCB. Successful automatic DFU entry remains a bench acceptance test.

## Run the app

```bash
cd projects/DFUk
npm ci
npm run dev
```

Open the localhost URL printed by Vite in desktop Chrome or Edge. Web Serial requires localhost or HTTPS. Safari and Firefox can view the instructions and download firmware but cannot use this installer. The app runs locally; it has no backend, account or upload service.

```bash
npm test                  # installer tests and native C firmware policy tests
npm run test:browser      # headless Chromium UI tests (Playwright)
npm run build             # verify release hashes, typecheck and build into dist/
npm run firmware:build    # ESP-IDF 5.5.2, or Docker image espressif/idf:v5.5.2
```

Use Node 24 (`nvm use`) and a C compiler/Python 3 for the tests. The firmware build uses an installed `idf.py` when available, otherwise Docker. Use ESP-IDF **5.5.2** for this release. Firmware has no OTA updater, Wi-Fi service or remote command interface.

For the browser tests, install Chromium once with `npx playwright install chromium`. They start and stop their own local Vite server and simulate serial interactions; they do not flash attached hardware.

## Deploy on Vercel

Import this repository with **Root Directory `projects/DFUk`**. The included configuration sets Vite, `npm ci`, `npm run build` and output directory `dist`. No environment variables are required. The cloud build uses the included firmware binaries; it does not need ESP-IDF or Docker.

For a standalone source ZIP, run `npm run package:vercel`. Extract `artifacts/DFUk-vercel.zip`, open its `DFUk` folder and run `npx vercel`. See [deployment instructions](docs/deployment.md) for repository and production deployment options.

## Install

1. Remove the source adapter, target Mac and terminal loads. Connect only the Spark Analyzer to the programming computer, using a USB data cable.
2. Hold SET / BOOT while connecting, then release it. Alternatively, hold SET, press RESET and release SET.
3. Complete the app's preparation checks and choose the Espressif USB JTAG/serial device.
4. The installer verifies all image SHA-256 hashes, identifies ESP32-C3 and 4 MB flash, erases the old firmware/settings, writes the images and checks their MD5 hashes on device. Chip identity does **not** prove board identity; confirm the Spark board yourself.
5. Unplug when installation finishes. The app does not reset into the new firmware while connected to the programming computer.

If a write fails, repeat the download-mode procedure. The ROM bootloader remains recoverable even with an incomplete application. Original firmware is available in the [manufacturer's WebApp project](https://github.com/tooyipjee/Spark-Analyzer/tree/master/PlatformIO/WebApp); build/flash it with PlatformIO to return the board to its original purpose. DFUk erases saved settings and does not create a backup.

For command-line installation with esptool 4.x, after reviewing the same preparation steps:

```bash
python -m esptool --chip esp32c3 --port PORT erase_flash
python -m esptool --chip esp32c3 --port PORT --after no_reset write_flash \
  0x0 public/firmware/dfuk-full.bin
```

Replace `PORT` with the board's serial port. The merged image alone does not erase old NVS; the first command is required for a fresh installation. Both commands concern the Spark Analyzer, not the Mac.

## Use the key

Build and validate the [controlled source adapter](docs/adapter.md), or modify the board to satisfy the same interface. Keep its independent 5 V supply powered. Save work on the target Mac, then connect the key to that model's DFU port.

The firmware waits five seconds after its own boot, establishes a 5 V / 500 mA PD contract and checks the Apple controller's action list. If the target reports both required actions, it saves an attempted latch, requests a reboot, waits at least two seconds and requests DFU. It does not restore or erase the Mac. A reset of the key preserves the latch. To rearm it, disconnect the target for at least 15 seconds **while keeping the adapter and Spark powered**.

An Apple action reply is only a controller response. It does not prove DFU enumeration. Remove the key and connect a servicing Mac with a suitable data cable; confirm DFU there before using [Apple's revive or restore workflow](https://support.apple.com/en-au/108900). Whether DFU persists across that cable change is included in the required bench tests. A future adapter with an isolated, switched servicing data path could avoid the cable change; this version does not implement one.

The target is Apple silicon Macs exposing actions `0x105` and `0x106`. No model is validated yet. T2 machines and newer controller variants are not promised compatible. Unsupported action lists produce no reboot request. Firmware faults keep source enable low and require a restart after the cause is corrected.

## Project layout

| Path | Purpose |
| --- | --- |
| `src/` | Responsive TypeScript installer using Web Serial and esptool-js |
| `firmware/main/` | Adapter control, NVS latch and source PD policy |
| `firmware/components/dfuk_core/` | Portable DFU state machine, limits and packet framing |
| `firmware/components/fusb302/` | Spark's I²C PD PHY driver |
| `public/firmware/` | Built images, merged image and checksummed manifest |
| `scripts/` | Build, packaging and integrity checks |
| `tests/`, `firmware/tests/` | Installer tests and host-compiled firmware simulations |
| `docs/` | Adapter interface, protocol evidence and bench procedure |

`npm run build` rejects firmware whose recorded source fingerprint differs from the current firmware implementation/configuration. Rebuild after firmware changes. `npm run release:prepare` also copies the documentation into the web app's downloads. SHA-256 checks detect corruption or stale assets; this is not a signed release system.

See [protocol evidence](docs/protocol.md), [validation](docs/validation.md) and [third-party notices](THIRD_PARTY_NOTICES.txt).
